#include "world.hpp"
#include "elements.hpp"

#include <sstream>
#include <algorithm>
#include <utility>

#ifdef LAP_DEBUG
#include <imgui.h>
#include <rlImGui.h>
#endif

// TODO: Add string serialization

namespace lapCore
{
    namespace
    {
        // Retained scenes keep their SoundPoints (and raylib playback handles)
        // alive. An inactive scene no longer updates, so its SoundSystem cannot
        // stop or pause playback on its own. Do it at the World scene-switch
        // boundary. Keep the initialized/playing state intact so returning to
        // the scene can resume its audio without recreating audio resources.
        void
        PauseSceneAudio(Scene* scene, bool paused)
        {
#if LAP_INCLUDE_SOUND_SYSTEM
            if (!scene || !IsAudioDeviceReady())
                return;

            auto sounds = scene->objects.view<ELEMENTS::SoundPoint>();
            for (auto [entity, sound] : sounds.each())
            {
                if (!sound.initialized || !sound.playing)
                    continue;

                if (sound.isMusic)
                {
                    if (!IsMusicValid(sound.musicPlayback))
                        continue;
                    if (paused)
                        PauseMusicStream(sound.musicPlayback);
                    else
                    {
                        sound.fadeInElapsed = 0.f;
                        sound.sceneMix = 1.f;
                        SetMusicVolume(sound.musicPlayback, 0.f);
                        ResumeMusicStream(sound.musicPlayback);
                    }
                }
                else
                {
                    // Non-streaming sounds are paused independently of their
                    // volume category.
                    if (!IsSoundValid(sound.soundPlayback))
                        continue;
                    if (paused)
                        PauseSound(sound.soundPlayback);
                    else
                    {
                        sound.fadeInElapsed = 0.f;
                        sound.sceneMix = 1.f;
                        SetSoundVolume(sound.soundPlayback, 0.f);
                        ResumeSound(sound.soundPlayback);
                    }
                }
            }
#else
            (void)scene;
            (void)paused;
#endif
        }
    } // namespace

    World::~World()
    {
        ClearScenes();
        delete prefabs;
        prefabs = nullptr;
    }

    void
    World::ClearScenes()
    {
        // A scene only belongs to the World once. Never separately delete
        // mainScene.
        mainScene = nullptr;
        pendingScene = nullptr;
        switchingScene = false;
        preloadSceneCallback = nullptr;
        auto ownedScenes = std::move(scenes);
        scenes.clear();
        for (Scene* scene : ownedScenes)
            delete scene;
    }

    Scene*
    World::AddScene(Scene* scene)
    {
        if (!scene || scene->world != this)
            return nullptr;

        if (std::find(scenes.begin(), scenes.end(), scene) != scenes.end())
            return scene;

        if (GetScene(scene->id))
        {
            EUTIL::dbgln("Cannot add duplicate scene ID.",
                         ETYPES::LogType::ERROR);
            return nullptr;
        }

        scenes.push_back(scene);
        if (!mainScene)
            mainScene = scene;
        return scene;
    }

    void
    World::SetScene(Scene* scene)
    {
        if (!scene ||
            std::find(scenes.begin(), scenes.end(), scene) == scenes.end())
        {
            EUTIL::dbgln("Scene switch rejected: target is not owned by World.",
                         ETYPES::LogType::ERROR);
            switchingScene = false;
            pendingScene = nullptr;
            preloadSceneCallback = nullptr;
            return;
        }

        // Do not let audio continue playing from a retained, inactive scene.
        // This pauses all SoundPoints, whether streamed music or sounds.
        // On reactivation, previously playing sounds/music can resume.
        if (mainScene != scene)
        {
            PauseSceneAudio(mainScene, true);
            mainScene = scene;
            PauseSceneAudio(mainScene, false);
        }
        switchingScene = false;
        pendingScene = nullptr;

        auto callback = std::move(preloadSceneCallback);
        preloadSceneCallback = nullptr;
        if (callback)
            callback();
    }

    void
    World::LoadScenes(entt::id_type mainID)
    {
        ClearScenes();

        for (const auto& data : project.scenes)
        {
            auto* scene = new Scene(this, data);
            if (!AddScene(scene))
            {
                delete scene;
                continue;
            }
        }

        if (Scene* target = GetScene(mainID))
            mainScene = target;
        else
            EUTIL::dbgln("Requested initial scene was not found.",
                         ETYPES::LogType::WARNING);
    }

    Scene*
    World::GetScene(entt::id_type sceneID)
    {
        for (Scene* scene : scenes)
            if (scene && scene->id == sceneID)
                return scene;
        return nullptr;
    }

    void
    World::SwitchScene(Scene* scene, std::function<void()> preloadCallback)
    {
        if (!scene ||
            std::find(scenes.begin(), scenes.end(), scene) == scenes.end())
        {
            EUTIL::dbgln("Scene switch rejected: unknown scene pointer.",
                         ETYPES::LogType::WARNING);
            return;
        }

        // Defer until App::Run has completed the current scene update.
        pendingScene = scene;
        switchingScene = true;
        preloadSceneCallback = std::move(preloadCallback);
    }

    void
    World::SwitchScene(entt::id_type sceneID,
                       std::function<void()> preloadCallback)
    {
        SwitchScene(GetScene(sceneID), std::move(preloadCallback));
    }

    void
    World::SwitchScene(const ProjectSceneData& scene_data,
                       std::function<void()> preloadCallback)
    {
        const entt::id_type targetID = HASH_ID(scene_data.name.c_str());
        Scene* target = GetScene(targetID);
        if (!target)
        {
            // Support a scene authored at runtime, without reloading existing
            // scenes.
            target = new Scene(this, scene_data);
            if (!AddScene(target))
            {
                delete target;
                return;
            }
        }
        SwitchScene(target, std::move(preloadCallback));
    }

    WindowProperties
    LoadWindowProperties(const lapCore::json& windowJson)
    {
        WindowProperties window_properties;

        if (windowJson.contains("title"))
            window_properties.title = windowJson["title"].get<std::string>();

        if (windowJson.contains("resolution"))
            window_properties.resolution = {windowJson["resolution"].at(0).get<float>(),
                                            windowJson["resolution"].at(1).get<float>()};

        if (windowJson.contains("logical-resolution"))
            window_properties.logical_resolution = {
                windowJson["logical-resolution"].at(0).get<float>(),
                windowJson["logical-resolution"].at(1).get<float>()};

        if (windowJson.contains("fullscreen"))
            window_properties.fullscreen = windowJson["fullscreen"].get<bool>();

        if (windowJson.contains("borderless"))
            window_properties.borderless = windowJson["borderless"].get<bool>();

        if (windowJson.contains("decorated"))
            window_properties.decorated = windowJson["decorated"].get<bool>();

        if (windowJson.contains("resizable"))
            window_properties.resizable = windowJson["resizable"].get<bool>();

        if (windowJson.contains("vsync"))
            window_properties.vsync = windowJson["vsync"].get<bool>();

        if (windowJson.contains("infinite-fps"))
            window_properties.infinite_fps = windowJson["infinite-fps"].get<bool>();

        if (windowJson.contains("max-fps"))
            window_properties.max_fps = windowJson["max-fps"].get<unsigned int>();

        return window_properties;
    }

    void
    World::LoadAssets()
    {
        // Maps resolve tilesets during parsing; load them after other assets.
        for (bool mapsOnly : {false, true})
        for (const auto& asset : project.assets)
        {
            if ((asset.type == "map") != mapsOnly) continue;
            const auto resolved = asset.path.is_absolute() ? asset.path :
                std::filesystem::path(GetApplicationDirectory()) / asset.path;
            std::string assetPath = resolved.lexically_normal().string();
            auto name = HASH(asset.name.c_str());

            if (asset.type == "texture")
            {
                auto texture = LoadTexture(assetPath.c_str());
                if (!IsTextureValid(texture)) { EUTIL::dbgln("Failed to load texture: " + assetPath, ETYPES::LogType::ERROR); continue; }

                for (const auto& data : asset.data)
                {
                    if (data.first == "gen-mipmaps")
                    {
                        if (data.second == "true")
                            GenTextureMipmaps(&texture);
                    }
                    else if (data.first == "filter")
                    {
                        if (data.second == "point")
                            SetTextureFilter(texture, TEXTURE_FILTER_POINT);
                        else if (data.second == "bilinear")
                            SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
                        else if (data.second == "trilinear")
                            SetTextureFilter(texture, TEXTURE_FILTER_TRILINEAR);
                        else if (data.second == "anisotropic-4x")
                            SetTextureFilter(texture,
                                             TEXTURE_FILTER_ANISOTROPIC_4X);
                        else if (data.second == "anisotropic-8x")
                            SetTextureFilter(texture,
                                             TEXTURE_FILTER_ANISOTROPIC_8X);
                        else if (data.second == "anisotropic-16x")
                            SetTextureFilter(texture,
                                             TEXTURE_FILTER_ANISOTROPIC_16X);
                    }
                    else if (data.first == "wrap")
                    {
                        if (data.second == "repeat")
                            SetTextureWrap(texture, TEXTURE_WRAP_REPEAT);
                        else if (data.second == "clamp")
                            SetTextureWrap(texture, TEXTURE_WRAP_CLAMP);
                        else if (data.second == "mirror-repeat")
                            SetTextureWrap(texture, TEXTURE_WRAP_MIRROR_REPEAT);
                        else if (data.second == "mirror-clamp")
                            SetTextureWrap(texture, TEXTURE_WRAP_MIRROR_CLAMP);
                    }
                }

                resources.textures.Load(name, {texture, assetPath});
            }
            else if (asset.type == "shader") {
                auto shader = LoadShader((assetPath + ".vs").c_str(), (assetPath + ".fs").c_str());
                if (!IsShaderValid(shader)) { EUTIL::dbgln("Failed to load shader: " + assetPath, ETYPES::LogType::ERROR); continue; }
                resources.shaders.Load(name, {shader, assetPath});
            }
            else if (asset.type == "music")
            {
                auto music = LoadMusicStream(assetPath.c_str());
                if (!IsMusicValid(music)) { EUTIL::dbgln("Failed to load music: " + assetPath, ETYPES::LogType::ERROR); continue; }

                for (const auto& data : asset.data)
                {
                    if (data.first == "looped")
                        data.second == "true" ? music.looping = true
                                              : music.looping = false;
                    else if (data.first == "volume")
                        SetMusicVolume(music, std::stof(data.second));
                    else if (data.first == "pan")
                        SetMusicPan(music, std::stof(data.second));
                    else if (data.first == "pitch")
                        SetMusicPitch(music, std::stof(data.second));
                }

                resources.music.Load(name, {music, assetPath});
            }
            else if (asset.type == "sound")
            {
                auto sound = LoadSound(assetPath.c_str());
                if (!IsSoundValid(sound)) { EUTIL::dbgln("Failed to load sound: " + assetPath, ETYPES::LogType::ERROR); continue; }

                for (const auto& data : asset.data)
                {
                    if (data.first == "volume")
                        SetSoundVolume(sound, std::stof(data.second));
                    else if (data.first == "pan")
                        SetSoundPan(sound, std::stof(data.second));
                    else if (data.first == "pitch")
                        SetSoundPitch(sound, std::stof(data.second));
                }

                resources.sounds.Load(name, {sound, assetPath});
            }
            else if (asset.type == "model")
            {
                auto model = LoadModel(assetPath.c_str());
                if (!IsModelValid(model)) { EUTIL::dbgln("Failed to load model: " + assetPath, ETYPES::LogType::ERROR); continue; }
                resources.models.Load(name, {model, assetPath});
            }
            else if (asset.type == "font")
            {
                auto font = LoadFont(assetPath.c_str());
                if (!IsFontValid(font))
                {
                    EUTIL::dbgln("Failed to load font: " + assetPath,
                                 ETYPES::LogType::ERROR);

                    continue;
                }

                resources.fonts.Load(name, {font, assetPath});
            }
            else if (asset.type == "image")
            {
                auto image = LoadImage(assetPath.c_str());
                if (!IsImageValid(image)) { EUTIL::dbgln("Failed to load image: " + assetPath, ETYPES::LogType::ERROR); continue; }

                for (const auto& data : asset.data)
                {
                    if (data.first == "premultiply")
                    {
                        if (data.second == "true")
                            ImageAlphaPremultiply(&image);
                    }
                    else if (data.first == "blur")
                        ImageBlurGaussian(&image, std::stof(data.second));
                    else if (data.first == "background-color")
                    {
                        Color c;
                        std::stringstream ss(data.second);
                        std::string value;
                        std::getline(ss, value, ',');
                        c.r = static_cast<unsigned char>(std::stoi(value));
                        std::getline(ss, value, ',');
                        c.g = static_cast<unsigned char>(std::stoi(value));
                        std::getline(ss, value, ',');
                        c.b = static_cast<unsigned char>(std::stoi(value));
                        std::getline(ss, value, ',');
                        c.a = static_cast<unsigned char>(std::stoi(value));
                        ImageClearBackground(&image, c);
                    }
                    else if (data.first == "brightness")
                        ImageColorBrightness(&image, std::stoi(data.second));
                    else if (data.first == "contrast")
                        ImageColorContrast(&image, std::stof(data.second));
                    else if (data.first == "grayscale")
                    {
                        if (data.second == "true")
                            ImageColorGrayscale(&image);
                    }
                    else if (data.first == "invert")
                    {
                        if (data.second == "true")
                            ImageColorInvert(&image);
                    }
                    else if (data.first == "tint")
                    {
                        Color c;
                        std::stringstream ss(data.second);
                        std::string value;
                        std::getline(ss, value, ',');
                        c.r = static_cast<unsigned char>(std::stoi(value));
                        std::getline(ss, value, ',');
                        c.g = static_cast<unsigned char>(std::stoi(value));
                        std::getline(ss, value, ',');
                        c.b = static_cast<unsigned char>(std::stoi(value));
                        std::getline(ss, value, ',');
                        c.a = static_cast<unsigned char>(std::stoi(value));
                        ImageColorTint(&image, c);
                    }
                    else if (data.first == "replace")
                    {
                        Color c, c2;
                        std::stringstream ss(data.second);
                        std::string value;
                        std::getline(ss, value, ',');
                        c.r = static_cast<unsigned char>(std::stoi(value));
                        std::getline(ss, value, ',');
                        c.g = static_cast<unsigned char>(std::stoi(value));
                        std::getline(ss, value, ',');
                        c.b = static_cast<unsigned char>(std::stoi(value));
                        std::getline(ss, value, ',');
                        c.a = static_cast<unsigned char>(std::stoi(value));

                        std::getline(ss, value, ',');
                        c2.r = static_cast<unsigned char>(std::stoi(value));
                        std::getline(ss, value, ',');
                        c2.g = static_cast<unsigned char>(std::stoi(value));
                        std::getline(ss, value, ',');
                        c2.b = static_cast<unsigned char>(std::stoi(value));
                        std::getline(ss, value, ',');
                        c2.a = static_cast<unsigned char>(std::stoi(value));
                        ImageColorReplace(&image, c, c2);
                    }
                    else if (data.first == "crop")
                    {
                        Rectangle r;
                        std::stringstream ss(data.second);
                        std::string value;
                        std::getline(ss, value, ',');
                        r.x = std::stof(value);
                        std::getline(ss, value, ',');
                        r.y = std::stof(value);
                        std::getline(ss, value, ',');
                        r.width = std::stof(value);
                        std::getline(ss, value, ',');
                        r.height = std::stof(value);

                        ImageCrop(&image, r);
                    }
                    else if (data.first == "dither")
                    {
                        int r, g, b, a;
                        std::stringstream ss(data.second);
                        std::string value;
                        std::getline(ss, value, ',');
                        r = std::stoi(value);
                        std::getline(ss, value, ',');
                        g = std::stoi(value);
                        std::getline(ss, value, ',');
                        b = std::stoi(value);
                        std::getline(ss, value, ',');
                        a = std::stoi(value);

                        ImageDither(&image, r, g, b, a);
                    }
                    else if (data.first == "alpha-clear")
                    {
                        Color c;
                        float t;
                        std::stringstream ss(data.second);
                        std::string value;
                        std::getline(ss, value, ',');
                        c.r = static_cast<unsigned char>(std::stoi(value));
                        std::getline(ss, value, ',');
                        c.g = static_cast<unsigned char>(std::stoi(value));
                        std::getline(ss, value, ',');
                        c.b = static_cast<unsigned char>(std::stoi(value));
                        std::getline(ss, value, ',');
                        c.a = static_cast<unsigned char>(std::stoi(value));
                        std::getline(ss, value, ',');
                        t = std::stof(value);

                        ImageAlphaClear(&image, c, t);
                    }
                    else if (data.first == "alpha-crop")
                        ImageAlphaCrop(&image, std::stof(data.second));
                    else if (data.first == "flip-horizontal")
                    {
                        if (data.second == "true")
                            ImageFlipHorizontal(&image);
                    }
                    else if (data.first == "flip-vertical")
                    {
                        if (data.second == "true")
                            ImageFlipVertical(&image);
                    }
                    else if (data.first == "compute-mipmaps")
                    {
                        if (data.second == "true")
                            ImageMipmaps(&image);
                    }
                    else if (data.first == "resize")
                    {
                        int w, h;
                        std::stringstream ss(data.second);
                        std::string value;
                        std::getline(ss, value, ',');
                        w = std::stoi(value);
                        std::getline(ss, value, ',');
                        h = std::stoi(value);
                        ImageResize(&image, w, h);
                    }
                    else if (data.first == "resize-nearest-neighbor")
                    {
                        int w, h;
                        std::stringstream ss(data.second);
                        std::string value;
                        std::getline(ss, value, ',');
                        w = std::stoi(value);
                        std::getline(ss, value, ',');
                        h = std::stoi(value);
                        ImageResizeNN(&image, w, h);
                    }
                    else if (data.first == "rotation")
                        ImageRotate(&image, std::stoi(data.second));
                    else if (data.first == "rotate-cw")
                    {
                        if (data.second == "true")
                            ImageRotateCW(&image);
                    }
                    else if (data.first == "rotate-ccw")
                    {
                        if (data.second == "true")
                            ImageRotateCCW(&image);
                    }
                }

                resources.images.Load(name, {image, assetPath});
            }
            else if (asset.type == "map")
            {
                Map map;

                // Handle map loading here
                for (const auto& data : asset.data)
                {
                    if (data.first == "map-type")
                    {
                        if (data.second == "tiled")
                        {
                            map.LoadFromTMJ(&resources, assetPath);
                        }
                        else if (data.second == "lapmap")
                        {
                            EUTIL::dbgln(
                                "Loading lapmap format is not yet implemented! "
                                "Map is empty.",
                                ETYPES::LogType::WARNING);
                        }
                    }
                }

                if (map.size.x > 0 && map.size.y > 0)
                    resources.maps.Load(name, {map, assetPath});
            }
            else if (asset.type == "tileset")
            {
                Tileset tileset;

                tileset.LoadFromTSJ(assetPath);
                resources.tilesets.Load(name, {tileset, assetPath});
            }
            else
                EUTIL::dbgln("Unknown asset type: " + asset.type +
                                 " for asset: " + asset.name,
                             ETYPES::LogType::WARNING);
        }
    }

    void
    World::LoadSettings(const std::string& settingsFilePath)
    {
        std::string fileStr = EUTIL::ReadFileToString(settingsFilePath);
        if (fileStr == "")
        {
            EUTIL::dbgln(
                "Could not get settings file, loading default for window.",
                ETYPES::LogType::NOTICE);
            window = WindowProperties();
            return;
        }

        auto settingsJson = lapCore::json::parse(fileStr);
        window = LoadWindowProperties(settingsJson["window"]);
    }

    void
    World::LoadWindow()
    {
        InitWindow(window.resolution.x, window.resolution.y,
                   window.title.c_str());
        if (!IsAudioDeviceReady())
            InitAudioDevice();

#ifdef LAP_DEBUG
        rlImGuiSetup(true);
        ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
#endif

        ResetWindowProperties();
        window.target = LoadRenderTexture(window.logical_resolution.x,
                                          window.logical_resolution.y);
        LoadAssets();
    }

    void
    World::ResetWindowProperties()
    {
        if (window.fullscreen)
            SetWindowState(FLAG_FULLSCREEN_MODE);
        if (window.borderless)
            SetWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
        if (window.resizable)
            SetWindowState(FLAG_WINDOW_RESIZABLE);
        if (!window.decorated)
            SetWindowState(FLAG_WINDOW_UNDECORATED);

        if (!window.vsync)
            if (window.infinite_fps)
                SetTargetFPS(-1);
            else
                SetTargetFPS(window.max_fps);
        else
            SetWindowState(FLAG_VSYNC_HINT);
    }

} // namespace lapCore
