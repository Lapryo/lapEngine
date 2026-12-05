#pragma once

#include <lap/config.hpp>
#if LAP_INCLUDE_RENDER_SYSTEM

#include "system.hpp"

#include "raylib.h"
#include "rlgl.h"
#include <string>
#include "eutil.hpp"

namespace lapCore::SYSTEMS
{
    inline std::string
    GetUIGradientFragmentShaderSource()
    {
        std::string source;

        switch (rlGetVersion())
        {
        case RL_OPENGL_ES_20:
            source = "#version 100\n"
                     "#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
                     "precision highp float;\n"
                     "#else\n"
                     "precision mediump float;\n"
                     "#endif\n"
                     "#define finalColor gl_FragColor\n";
            break;
        case RL_OPENGL_ES_30:
            source = "#version 300 es\n"
                     "precision highp float;\n"
                     "out vec4 finalColor;\n";
            break;
        case RL_OPENGL_21:
            source = "#version 120\n"
                     "#define finalColor gl_FragColor\n";
            break;
        default:
            source = "#version 330\n"
                     "out vec4 finalColor;\n";
            break;
        }

        source += R"(

uniform vec2 rectPosition;
uniform vec2 rectSize;

uniform vec4 colors[16];
uniform int colorCount;
uniform float angle;

void main()
{
    if (colorCount <= 0)
    {
        finalColor = vec4(0.0);
        return;
    }

    if (colorCount == 1)
    {
        finalColor = colors[0];
        return;
    }

    vec2 uv = (gl_FragCoord.xy - rectPosition) / rectSize;

    vec2 direction = vec2(
        cos(angle),
        sin(angle)
    );

    vec2 centered = uv - vec2(0.5);

    float projection = dot(centered, direction);

    float t = projection + 0.5;
    t = clamp(t, 0.0, 1.0);

    float scaled = t * float(colorCount - 1);

    int index = int(floor(scaled));
    float localT = fract(scaled);

    if (index >= colorCount - 1)
    {
        index = colorCount - 2;
        localT = 1.0;
    }

    // GLES 2.0 requires constant-index expressions for uniform arrays
    // in fragment shaders. A fixed-bound loop satisfies that restriction.
    vec4 result = colors[0];
    for (int i = 0; i < 15; ++i)
    {
        if (i == index)
        {
            result = mix(colors[i], colors[i + 1], localT);
        }
    }

    finalColor = result;
})";

        return source;
    }

    class RenderSystem : public System
    {
    public:
        // TODO: Add support for models and custom 2d shapes
        enum class RenderType
        {
            Sprite,
            Text,
            Rect,
            Image,
            Ellipse,
            Line,
            Polygon,
            Model
        };

        struct RenderEntry
        {
            Object entity;
            int zlayer, ySort;
            bool isScreenSpace;
            RenderType type;
        };

        std::vector<RenderEntry> worldSpace, screenSpace;

        ~RenderSystem()
        {
            if (UIGradient_fragShader.id != 0 &&
                UIGradient_fragShader.id != rlGetShaderIdDefault())
            {
                UnloadShader(UIGradient_fragShader);
            }
        }

        RenderSystem(Scene* scene, unsigned int order) : System(order, scene)
        {
            const std::string shaderSource =
                GetUIGradientFragmentShaderSource();
            UIGradient_fragShader =
                LoadShaderFromMemory(nullptr, shaderSource.c_str());

            gradientColorLocation =
                GetShaderLocation(UIGradient_fragShader, "colors[0]");

            gradientColorCountLocation =
                GetShaderLocation(UIGradient_fragShader, "colorCount");

            gradientAngleLocation =
                GetShaderLocation(UIGradient_fragShader, "angle");

            gradientRectPositionLocation =
                GetShaderLocation(UIGradient_fragShader, "rectPosition");

            gradientRectSizeLocation =
                GetShaderLocation(UIGradient_fragShader, "rectSize");
        }

        void
        Update(float deltaTime) override;

        void
        Connect();
        void
        Disconnect() override;
        void
        OnRenderableUpdated(entt::registry& registry, Object entity);

        void
        RebuildRenderList();

        std::vector<RenderEntry> renderList;
        bool needsResort = true;

        ETYPES::DebugLevel debugLevel = ETYPES::DebugLevel::NONE;

        std::string
        GetName() const override
        {
            return "render";
        }

    private:
        Shader UIGradient_fragShader;

        int gradientColorLocation{-1};
        int gradientColorCountLocation{-1};
        int gradientAngleLocation{-1};

        int gradientRectPositionLocation{-1};
        int gradientRectSizeLocation{-1};
    };
} // namespace lapCore::SYSTEMS

#endif
