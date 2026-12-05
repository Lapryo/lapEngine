#include "systems/render_sys.hpp"
#include "world.hpp"
#include "elements.hpp"
#include "raymath.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

namespace lapCore::SYSTEMS
{
    namespace
    {
        // Preserve authored newlines. Wrap words inside the frame; an
        // individual oversize word wraps by UTF-8 codepoint instead of
        // overflowing the panel.
        std::vector<std::string>
        WrapLabelText(const std::string& text, Font font, float size,
                      float spacing, float maxWidth)
        {
            std::vector<std::string> lines;
            if (maxWidth <= 0.f)
                return {text};
            auto fits = [&](const std::string& value)
            {
                return MeasureTextEx(font, value.c_str(), size, spacing).x <=
                       maxWidth;
            };
            std::string line;
            auto commit = [&]()
            {
                lines.push_back(line);
                line.clear();
            };
            auto appendWord = [&](const std::string& word)
            {
                if (word.empty())
                    return;
                std::string candidate = line.empty() ? word : line + " " + word;
                if (fits(candidate))
                {
                    line = std::move(candidate);
                    return;
                }
                if (!line.empty())
                    commit();
                if (fits(word))
                {
                    line = word;
                    return;
                }
                // UTF-8 codepoint boundaries (non-ASCII glyphs remain intact).
                for (std::size_t i = 0; i < word.size();)
                {
                    const unsigned char c = static_cast<unsigned char>(word[i]);
                    const std::size_t span = (c < 0x80)   ? 1
                                             : (c < 0xE0) ? 2
                                             : (c < 0xF0) ? 3
                                                          : 4;
                    const std::string glyph =
                        word.substr(i, std::min(span, word.size() - i));
                    if (!line.empty() && !fits(line + glyph))
                        commit();
                    line += glyph;
                    i += glyph.size();
                }
            };
            std::string word;
            for (char ch : text)
            {
                if (ch == ' ' || ch == '\t' || ch == '\n')
                {
                    appendWord(word);
                    word.clear();
                    if (ch == '\n')
                        commit();
                }
                else
                    word.push_back(ch);
            }
            appendWord(word);
            lines.push_back(line);
            return lines;
        }

        // The visible (top-left based) rectangle and its local rotation pivot.
        struct DrawGeometry
        {
            Rectangle rect{};
            Vector2 anchor{};
            float rotation = 0.0f; // raylib degrees
        };

        Vector2
        GetAnchor(const ETYPES::UITransform& transform, float width,
                  float height)
        {
            return {
                width * transform.anchor.scale.x + transform.anchor.offset.x,
                height * transform.anchor.scale.y + transform.anchor.offset.y};
        }

        // Screen-space UI has already been positioned (including its anchor)
        // by GUISystem. World-space UI is authored in local coordinates and
        // must resolve its anchor here instead; its physics body supplies the
        // final world-space translation.
        DrawGeometry
        GetUIGeometry(Scene* scene, entt::registry& registry, Object entity,
                      const ETYPES::UITransform& transform, bool isScreenSpace)
        {
            DrawGeometry out{};
            out.rotation = transform.rotation;

            if (isScreenSpace)
            {
                out.rect = transform.absoluteRect;
            }
            else
            {
                Rectangle parent = transform.parentAbsRect;

                // A world object with no resolved UI parent uses the logical
                // canvas for its scale-based position/size components.
                if (parent.width == 0.0f && parent.height == 0.0f)
                {
                    const Vector2 size =
                        scene->world->window.logical_resolution;
                    parent = {0.0f, 0.0f, size.x, size.y};
                }

                const float width = parent.width * transform.size.scale.x +
                                    transform.size.offset.x;
                const float height = parent.height * transform.size.scale.y +
                                     transform.size.offset.y;
                const Vector2 anchor = GetAnchor(transform, width, height);

                out.rect = {
                    parent.x + parent.width * transform.position.scale.x +
                        transform.position.offset.x - anchor.x,
                    parent.y + parent.height * transform.position.scale.y +
                        transform.position.offset.y - anchor.y,
                    width, height};

                // Transform2D is physics-owned, not a second set of UI layout
                // parameters. Its position is the Box2D body's world position.
                if (const auto* physics =
                        registry.try_get<ELEMENTS::Transform2D>(entity))
                {
                    out.rect.x += physics->position.x;
                    out.rect.y += physics->position.y;
                    out.rotation += physics->rotation;
                }
            }

            out.anchor = GetAnchor(transform, out.rect.width, out.rect.height);
            return out;
        }

        // raylib's DrawRectanglePro / DrawTexturePro interprets destination.x/y
        // as the rotation pivot when origin != {0,0}. Geometry.rect, however,
        // is always the actual unrotated top-left rectangle.
        Rectangle
        PivotDestination(const DrawGeometry& geometry)
        {
            return {geometry.rect.x + geometry.anchor.x,
                    geometry.rect.y + geometry.anchor.y, geometry.rect.width,
                    geometry.rect.height};
        }

        // Returns a conservative axis-aligned bound in the same coordinate
        // system as geometry.rect; culling MUST happen after physics
        // translation.
        Rectangle
        RotatedBounds(const DrawGeometry& geometry)
        {
            const Rectangle rect = geometry.rect;
            if (geometry.rotation == 0.0f)
                return rect;

            const float radians = geometry.rotation * DEG2RAD;
            const float cosine = cos(radians);
            const float sine = sin(radians);
            const Vector2 pivot = {rect.x + geometry.anchor.x,
                                   rect.y + geometry.anchor.y};

            const Vector2 corners[4] = {
                {-geometry.anchor.x, -geometry.anchor.y},
                {rect.width - geometry.anchor.x, -geometry.anchor.y},
                {rect.width - geometry.anchor.x,
                 rect.height - geometry.anchor.y},
                {-geometry.anchor.x, rect.height - geometry.anchor.y}};

            float minX = std::numeric_limits<float>::infinity();
            float minY = std::numeric_limits<float>::infinity();
            float maxX = -std::numeric_limits<float>::infinity();
            float maxY = -std::numeric_limits<float>::infinity();

            for (const Vector2& corner : corners)
            {
                const float x = pivot.x + corner.x * cosine - corner.y * sine;
                const float y = pivot.y + corner.x * sine + corner.y * cosine;
                minX = std::min(minX, x);
                minY = std::min(minY, y);
                maxX = std::max(maxX, x);
                maxY = std::max(maxY, y);
            }

            return {minX, minY, maxX - minX, maxY - minY};
        }

        // Original sprite convention: destRect.x/y is the drawing pivot,
        // not the visible rectangle's top-left corner. Preserve that behavior.
        // DrawTexturePro itself receives the pivot as destination.x/y.
        DrawGeometry
        GetSpriteGeometry(const ELEMENTS::Sprite& sprite,
                          const ELEMENTS::Transform2D* physics,
                          bool isScreenSpace)
        {
            Rectangle destination = sprite.destRect;
            float rotation = 0.0f;

            if (!isScreenSpace && physics)
            {
                destination.x += physics->position.x;
                destination.y += physics->position.y;
                destination.width *= physics->scale.x;
                destination.height *= physics->scale.y;
                rotation = physics->rotation;
            }

            DrawGeometry out{};
            out.anchor = {destination.width * 0.5f, destination.height * 0.5f};
            out.rect = {destination.x - out.anchor.x,
                        destination.y - out.anchor.y, destination.width,
                        destination.height};
            out.rotation = rotation;
            return out;
        }

        // Keep the original tiny atlas-edge inset for Sprite source rectangles.
        Rectangle
        InsetSpriteSource(Rectangle source)
        {
            constexpr float INSET = 0.01f;
            if (source.width > 0.0f)
            {
                source.x += INSET;
                source.width -= 2.0f * INSET;
            }
            else
            {
                source.x -= INSET;
                source.width += 2.0f * INSET;
            }

            if (source.height > 0.0f)
            {
                source.y += INSET;
                source.height -= 2.0f * INSET;
            }
            else
            {
                source.y -= INSET;
                source.height += 2.0f * INSET;
            }
            return source;
        }
    } // namespace

    void
    RenderSystem::Connect()
    {
        auto& registry = scene->objects;
        registry.on_construct<ELEMENTS::Sprite>()
            .connect<&RenderSystem::OnRenderableUpdated>(*this);
        registry.on_update<ELEMENTS::Sprite>()
            .connect<&RenderSystem::OnRenderableUpdated>(*this);
        registry.on_destroy<ELEMENTS::Sprite>()
            .connect<&RenderSystem::OnRenderableUpdated>(*this);

        registry.on_construct<ELEMENTS::UIImage>()
            .connect<&RenderSystem::OnRenderableUpdated>(*this);
        registry.on_update<ELEMENTS::UIImage>()
            .connect<&RenderSystem::OnRenderableUpdated>(*this);
        registry.on_destroy<ELEMENTS::UIImage>()
            .connect<&RenderSystem::OnRenderableUpdated>(*this);

        registry.on_construct<ELEMENTS::UITextLabel>()
            .connect<&RenderSystem::OnRenderableUpdated>(*this);
        registry.on_update<ELEMENTS::UITextLabel>()
            .connect<&RenderSystem::OnRenderableUpdated>(*this);
        registry.on_destroy<ELEMENTS::UITextLabel>()
            .connect<&RenderSystem::OnRenderableUpdated>(*this);

        registry.on_construct<ELEMENTS::UIFrame>()
            .connect<&RenderSystem::OnRenderableUpdated>(*this);
        registry.on_update<ELEMENTS::UIFrame>()
            .connect<&RenderSystem::OnRenderableUpdated>(*this);
        registry.on_destroy<ELEMENTS::UIFrame>()
            .connect<&RenderSystem::OnRenderableUpdated>(*this);
    }

    void
    RenderSystem::Disconnect()
    {
        auto& registry = scene->objects;
        registry.on_construct<ELEMENTS::Sprite>()
            .disconnect<&RenderSystem::OnRenderableUpdated>(*this);
        registry.on_update<ELEMENTS::Sprite>()
            .disconnect<&RenderSystem::OnRenderableUpdated>(*this);
        registry.on_destroy<ELEMENTS::Sprite>()
            .disconnect<&RenderSystem::OnRenderableUpdated>(*this);

        registry.on_construct<ELEMENTS::UIImage>()
            .disconnect<&RenderSystem::OnRenderableUpdated>(*this);
        registry.on_update<ELEMENTS::UIImage>()
            .disconnect<&RenderSystem::OnRenderableUpdated>(*this);
        registry.on_destroy<ELEMENTS::UIImage>()
            .disconnect<&RenderSystem::OnRenderableUpdated>(*this);

        registry.on_construct<ELEMENTS::UITextLabel>()
            .disconnect<&RenderSystem::OnRenderableUpdated>(*this);
        registry.on_update<ELEMENTS::UITextLabel>()
            .disconnect<&RenderSystem::OnRenderableUpdated>(*this);
        registry.on_destroy<ELEMENTS::UITextLabel>()
            .disconnect<&RenderSystem::OnRenderableUpdated>(*this);

        registry.on_construct<ELEMENTS::UIFrame>()
            .disconnect<&RenderSystem::OnRenderableUpdated>(*this);
        registry.on_update<ELEMENTS::UIFrame>()
            .disconnect<&RenderSystem::OnRenderableUpdated>(*this);
        registry.on_destroy<ELEMENTS::UIFrame>()
            .disconnect<&RenderSystem::OnRenderableUpdated>(*this);
    }

    void
    RenderSystem::OnRenderableUpdated(entt::registry& registry, Object object)
    {
        needsResort = true;
    }

    void
    RenderSystem::RebuildRenderList()
    {
        auto& registry = scene->objects;
        renderList.clear();
        renderList.reserve(registry.storage<ELEMENTS::Sprite>().size() +
                           registry.storage<ELEMENTS::UIImage>().size() +
                           registry.storage<ELEMENTS::UITextLabel>().size() +
                           registry.storage<ELEMENTS::UIFrame>().size());

        for (auto [entity, sprite] : registry.view<ELEMENTS::Sprite>().each())
            renderList.push_back(
                {entity, sprite.renderable.zlayer, sprite.renderable.ySort,
                 sprite.renderable.isScreenSpace, RenderType::Sprite});

        for (auto [entity, image] : registry.view<ELEMENTS::UIImage>().each())
            renderList.push_back({entity, image.sprite.renderable.zlayer,
                                  image.sprite.renderable.ySort,
                                  image.sprite.renderable.isScreenSpace,
                                  RenderType::Image});

        for (auto [entity, text] :
             registry.view<ELEMENTS::UITextLabel>().each())
            renderList.push_back({entity, text.frame.renderable.zlayer,
                                  text.frame.renderable.ySort,
                                  text.frame.renderable.isScreenSpace,
                                  RenderType::Text});

        for (auto [entity, frame] : registry.view<ELEMENTS::UIFrame>().each())
        {
            // Scene root is a layout canvas, never a visible overlay.
            if (entity == scene->root)
                continue;
            renderList.push_back(
                {entity, frame.renderable.zlayer, frame.renderable.ySort,
                 frame.renderable.isScreenSpace, RenderType::Rect});
        }

        std::sort(renderList.begin(), renderList.end(),
                  [](const auto& a, const auto& b)
                  {
                      if (a.isScreenSpace != b.isScreenSpace)
                          return !a.isScreenSpace;
                      if (a.zlayer != b.zlayer)
                          return a.zlayer < b.zlayer;
                      return a.ySort < b.ySort;
                  });

        needsResort = false;
    }

    void
    RenderSystem::Update(float deltaTime)
    {
        auto& registry = scene->objects;
        if (needsResort)
            RebuildRenderList();

        // These are retained member std::vectors. Clearing at the start also
        // avoids accumulating entries if a previous update returned
        // prematurely.
        worldSpace.clear();
        screenSpace.clear();
        worldSpace.reserve(renderList.size());
        screenSpace.reserve(renderList.size());

        for (const auto& entry : renderList)
        {
            if (entry.isScreenSpace)
                screenSpace.push_back(entry);
            else
                worldSpace.push_back(entry);
        }

        const Vector2 resolution = scene->world->window.logical_resolution;

        // Keep viewport testing here: IsRectangleInViewportSpace may be a
        // RenderSystem member rather than a free function in some lapEngine
        // builds.
        auto isVisible = [&](const DrawGeometry& geometry, Camera2D* camera)
        {
            return EUTIL::IsRectangleInViewportSpace(RotatedBounds(geometry),
                                                     resolution, camera);
        };

        auto drawSprite = [&](Object obj, Camera2D* camera)
        {
            auto* sprite = registry.try_get<ELEMENTS::Sprite>(obj);
            if (!sprite || !EUTIL::isRenderableVisible(sprite->renderable))
                return;

            auto textureAsset =
                scene->world->resources.textures.GetAsset(sprite->textureID);
            if (!textureAsset)
                return;

            const DrawGeometry geometry = GetSpriteGeometry(
                *sprite, registry.try_get<ELEMENTS::Transform2D>(obj),
                sprite->renderable.isScreenSpace);

            sprite->renderable.drawRect = geometry.rect;
            if (sprite->renderable.culling && !isVisible(geometry, camera))
                return;

            DrawTexturePro(*textureAsset, InsetSpriteSource(sprite->sourceRect),
                           PivotDestination(geometry), geometry.anchor,
                           geometry.rotation, sprite->renderable.tint);
        };

        auto drawImage = [&](Object obj, Camera2D* camera)
        {
            auto* image = registry.try_get<ELEMENTS::UIImage>(obj);
            if (!image || !EUTIL::isRenderableVisible(image->sprite.renderable))
                return;

            auto* textureEntry = scene->world->resources.textures.TryGet(
                image->sprite.textureID);
            if (!textureEntry)
                return;

            const DrawGeometry geometry =
                GetUIGeometry(scene, registry, obj, image->transform,
                              image->sprite.renderable.isScreenSpace);

            image->sprite.renderable.drawRect = geometry.rect;
            if (image->sprite.renderable.culling &&
                !isVisible(geometry, camera))
                return;

            DrawTexturePro(textureEntry->asset, image->sprite.sourceRect,
                           PivotDestination(geometry), geometry.anchor,
                           geometry.rotation, image->sprite.renderable.tint);
        };

        auto drawRect = [&](Object obj, Camera2D* camera)
        {
            auto* frame = registry.try_get<ELEMENTS::UIFrame>(obj);
            if (!frame || !EUTIL::isRenderableVisible(frame->renderable))
                return;

            const DrawGeometry geometry =
                GetUIGeometry(scene, registry, obj, frame->transform,
                              frame->renderable.isScreenSpace);

            frame->renderable.drawRect = geometry.rect;
            if (frame->renderable.culling && !isVisible(geometry, camera))
                return;

            const Rectangle destination = PivotDestination(geometry);
            auto* gradient = registry.try_get<ELEMENTS::UIGradient>(obj);

            if (!gradient)
            {
                DrawRectanglePro(destination, geometry.anchor,
                                 geometry.rotation, frame->renderable.tint);
            }
            else
            {
                const int colorCount = std::min(
                    static_cast<int>(gradient->colorPoints.size()), 16);
                if (colorCount == 0)
                    return;

                float colorData[16 * 4]{};
                for (int i = 0; i < colorCount; ++i)
                {
                    colorData[i * 4 + 0] = gradient->colorPoints[i].r / 255.0f;
                    colorData[i * 4 + 1] = gradient->colorPoints[i].g / 255.0f;
                    colorData[i * 4 + 2] = gradient->colorPoints[i].b / 255.0f;
                    colorData[i * 4 + 3] = gradient->colorPoints[i].a / 255.0f;
                }

                const float angle = gradient->angle * DEG2RAD;
                const Vector2 rectPosition = {geometry.rect.x, geometry.rect.y};
                const Vector2 rectSize = {geometry.rect.width,
                                          geometry.rect.height};

                SetShaderValueV(UIGradient_fragShader, gradientColorLocation,
                                colorData, SHADER_UNIFORM_VEC4, colorCount);
                SetShaderValue(UIGradient_fragShader,
                               gradientColorCountLocation, &colorCount,
                               SHADER_UNIFORM_INT);
                SetShaderValue(UIGradient_fragShader, gradientAngleLocation,
                               &angle, SHADER_UNIFORM_FLOAT);
                SetShaderValue(UIGradient_fragShader,
                               gradientRectPositionLocation, &rectPosition,
                               SHADER_UNIFORM_VEC2);
                SetShaderValue(UIGradient_fragShader, gradientRectSizeLocation,
                               &rectSize, SHADER_UNIFORM_VEC2);

                BeginShaderMode(UIGradient_fragShader);
                DrawRectanglePro(destination, geometry.anchor,
                                 geometry.rotation, WHITE);
                EndShaderMode();
            }

            if (debugLevel != ETYPES::DebugLevel::NONE)
            {
                const Vector2 pivot = {destination.x, destination.y};
                DrawCircleV(pivot, 2.0f, PURPLE);
                DrawRectangleLinesEx(RotatedBounds(geometry), 1.0f, PURPLE);
            }
        };

        auto drawText = [&](Object obj, Camera2D* camera)
        {
            auto* label = registry.try_get<ELEMENTS::UITextLabel>(obj);
            if (!label || !EUTIL::isRenderableVisible(label->frame.renderable))
                return;

            const DrawGeometry geometry =
                GetUIGeometry(scene, registry, obj, label->frame.transform,
                              label->frame.renderable.isScreenSpace);

            label->frame.renderable.drawRect = geometry.rect;
            if (label->frame.renderable.culling && !isVisible(geometry, camera))
                return;

            Font font = GetFontDefault();
            auto* foundFont =
                scene->world->resources.fonts.TryGet(label->fontID);
            if (foundFont)
                font = foundFont->asset;

            const float usableWidth =
                std::max(0.f, geometry.rect.width - label->padding.left -
                                  label->padding.right);
            const std::vector<std::string> lines =
                label->wordWrap
                    ? WrapLabelText(label->text, font, label->fontSize,
                                    label->spacing, usableWidth)
                    : std::vector<std::string>{label->text};
            const float lineHeight = label->fontSize * 1.5f;
            float maxLineWidth = 0.f;
            for (const auto& line : lines)
                maxLineWidth = std::max(
                    maxLineWidth, MeasureTextEx(font, line.c_str(),
                                                label->fontSize, label->spacing)
                                      .x);
            const float totalHeight =
                label->wordWrap ? static_cast<float>(lines.size()) * lineHeight
                                : MeasureTextEx(font, label->text.c_str(),
                                                label->fontSize, label->spacing)
                                      .y;

            float top = geometry.rect.y + label->padding.top;
            if (label->alignment.vertical == ETYPES::VerticalAlignment::MIDDLE)
                top += (geometry.rect.height - label->padding.top -
                        label->padding.bottom - totalHeight) *
                       0.5f;
            else if (label->alignment.vertical ==
                     ETYPES::VerticalAlignment::BOTTOM)
                top += geometry.rect.height - label->padding.top -
                       label->padding.bottom - totalHeight;

            label->textDrawRect = {geometry.rect.x + label->padding.left, top,
                                   maxLineWidth, totalHeight};
            const Vector2 pivot = {geometry.rect.x + geometry.anchor.x,
                                   geometry.rect.y + geometry.anchor.y};
            for (std::size_t index = 0; index < lines.size(); ++index)
            {
                const float width =
                    MeasureTextEx(font, lines[index].c_str(), label->fontSize,
                                  label->spacing)
                        .x;
                float x = geometry.rect.x + label->padding.left;
                if (label->alignment.horizontal ==
                    ETYPES::HorizontalAlignment::MIDDLE)
                    x += (usableWidth - width) * 0.5f;
                else if (label->alignment.horizontal ==
                         ETYPES::HorizontalAlignment::RIGHT)
                    x += usableWidth - width;
                const float y = top + static_cast<float>(index) * lineHeight;
                const Vector2 origin = {pivot.x - x, pivot.y - y};
                DrawTextPro(font, lines[index].c_str(), pivot, origin,
                            geometry.rotation, label->fontSize, label->spacing,
                            label->frame.renderable.tint);
            }
        };

        auto drawEntries =
            [&](const std::vector<RenderEntry>& entries, Camera2D* camera)
        {
            for (const auto& entry : entries)
            {
                switch (entry.type)
                {
                case RenderType::Sprite:
                    drawSprite(entry.entity, camera);
                    break;
                case RenderType::Image:
                    drawImage(entry.entity, camera);
                    break;
                case RenderType::Rect:
                    drawRect(entry.entity, camera);
                    break;
                case RenderType::Text:
                    drawText(entry.entity, camera);
                    break;
                default:
                    break;
                }
            }
        };

        // World-space renderables are drawn once per camera.
        for (auto [entity, camera] : registry.view<Camera2D>().each())
        {
            BeginMode2D(camera);
            drawEntries(worldSpace, &camera);
            EndMode2D();
        }

        // Screen-space renderables are drawn outside any camera transform.
        drawEntries(screenSpace, nullptr);

        // GUISystem::Update() already resets/recomputes UIList state before
        // rendering. Do not reset that state again at the end of this update.
        worldSpace.clear();
        screenSpace.clear();
    }

} // namespace lapCore::SYSTEMS
