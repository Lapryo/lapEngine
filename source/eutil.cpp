#include "eutil.hpp"

#include <iostream>
#include <fstream>
#include <sstream>

namespace lapCore::EUTIL
{
    std::string
    ReadFileToString(const std::filesystem::path& filePath, bool withPrefix)
    {
        std::string fullPath =
            withPrefix ? GetApplicationDirectory() + filePath.string()
                       : filePath.string();
        std::ifstream file(fullPath);

        if (!file.is_open())
        {
            std::cerr << "Failed.\n";
            return "";
        }

        std::stringstream buffer;
        buffer << file.rdbuf();
        file.close();

        return buffer.str();
    }

    void
    WriteStringToFile(const std::string& filePath, const std::string& data)
    {
        std::ofstream file(GetApplicationDirectory() + filePath);
        if (!file.is_open())
        {
            std::cerr << "Failed to open file for writing: " << filePath
                      << "\n";
            return;
        }

        file << data;
        file.close();
    }

    nlohmann::json
    ReadFileToJsonObject(const std::string& filePath, bool withPrefix)
    {
        return nlohmann::json::parse(ReadFileToString(filePath, withPrefix));
    }

    bool
    IsPointInViewportSpace(::Vector2 point, ::Vector2 logicalResolution,
                           Camera2D* camera)
    {
        if (!camera)
        {
            return point.x >= 0.0f && point.x < logicalResolution.x &&
                   point.y >= 0.0f && point.y < logicalResolution.y;
        }

        ::Vector2 topLeft = GetScreenToWorld2D({0.0f, 0.0f}, *camera);

        ::Vector2 bottomRight = GetScreenToWorld2D(
            {logicalResolution.x, logicalResolution.y}, *camera);

        return point.x >= topLeft.x && point.x < bottomRight.x &&
               point.y >= topLeft.y && point.y < bottomRight.y;
    }

    bool
    IsRectangleInViewportSpace(Rectangle rect, ::Vector2 logicalResolution,
                               Camera2D* camera)
    {
        Rectangle viewport = GetCameraViewport(logicalResolution, camera);

        return CheckCollisionRecs(rect, viewport);
    }

    Rectangle
    GetCameraViewport(::Vector2 logicalResolution, Camera2D* camera)
    {
        if (!camera)
        {
            return {0.0f, 0.0f, logicalResolution.x, logicalResolution.y};
        }

        float width = logicalResolution.x / camera->zoom;
        float height = logicalResolution.y / camera->zoom;

        float x = camera->target.x - camera->offset.x / camera->zoom;

        float y = camera->target.y - camera->offset.y / camera->zoom;

        return {x, y, width, height};
    }

    ::Vector2
    GetMouseInViewportSpace(::Vector2 logicalResolution)
    {
        ::Vector2 mouse = GetMousePosition();

        float screenWidth = (float)GetScreenWidth();
        float screenHeight = (float)GetScreenHeight();

        float screenAspect = screenWidth / screenHeight;
        float targetAspect = (float)logicalResolution.x / logicalResolution.y;

        float scale;
        float offsetX = 0;
        float offsetY = 0;
        float drawWidth;
        float drawHeight;

        if (screenAspect > targetAspect)
        {
            // Screen is wider than target — add pillarboxes
            scale = screenHeight / logicalResolution.y;
            drawWidth = logicalResolution.x * scale;
            drawHeight = screenHeight;
            offsetX = (screenWidth - drawWidth) * 0.5f;
        }
        else
        {
            // Screen is taller — add letterboxes
            scale = screenWidth / logicalResolution.x;
            drawWidth = screenWidth;
            drawHeight = logicalResolution.y * scale;
            offsetY = (screenHeight - drawHeight) * 0.5f;
        }

        // Translate mouse to logical coordinate space
        mouse.x = (mouse.x - offsetX) / scale;
        mouse.y = (mouse.y - offsetY) / scale;

        return mouse;
    }

    Rectangle
    UITransformToRect(ETYPES::UITransform transform, Vector2 logicalResolution)
    {
        Rectangle rect;

        auto posVec =
            EUTIL::FrameVectorToVec2(transform.position, logicalResolution);
        auto sizeVec =
            EUTIL::FrameVectorToVec2(transform.size, logicalResolution);

        rect.x = posVec.x;
        rect.y = posVec.y;
        rect.width = sizeVec.x;
        rect.height = sizeVec.y;

        return rect;
    }

    ::Vector2
    FrameVectorToVec2(ETYPES::FrameVector vector, Vector2 logicalResolution)
    {
        Vector2 vec;

        vec.x = vector.scale.x * logicalResolution.x + vector.offset.x;
        vec.y = vector.scale.y * logicalResolution.y + vector.offset.y;

        return vec;
    }

    void
    dbgln(const std::string& message, ETYPES::LogType type)
    {
        switch (type)
        {
        case ETYPES::LogType::INFO:
            if (ETYPES::DefaultDebugLevel == ETYPES::DebugLevel::HIGH)
                std::cout << Console::_BLUE << "[INFO] " << Console::_RESET
                          << message << '\n';
            break;
        case ETYPES::LogType::NOTICE:
            if (ETYPES::DefaultDebugLevel >= ETYPES::DebugLevel::MEDIUM)
                std::cout << Console::_GREEN << "[NOTICE] " << Console::_RESET
                          << message << '\n';
            break;
        case ETYPES::LogType::WARNING:
            if (ETYPES::DefaultDebugLevel >= ETYPES::DebugLevel::MEDIUM)
                std::cout << Console::_YELLOW << "[WARNING] " << Console::_RESET
                          << message << '\n';
            break;
        case ETYPES::LogType::ERROR:
            if (ETYPES::DefaultDebugLevel >= ETYPES::DebugLevel::LOW)
                std::cout << Console::_RED << "[ERROR] " << Console::_RESET
                          << message << '\n';
            break;
        }
    }

    void
    dbgln(const std::string& message, const char* colorCode,
          ETYPES::LogType type)
    {
        switch (type)
        {
        case ETYPES::LogType::INFO:
            if (ETYPES::DefaultDebugLevel == ETYPES::DebugLevel::HIGH)
                std::cout << Console::_BLUE << "[INFO] " << Console::_RESET
                          << colorCode << message << Console::_RESET << '\n';
            break;
        case ETYPES::LogType::NOTICE:
            if (ETYPES::DefaultDebugLevel >= ETYPES::DebugLevel::MEDIUM)
                std::cout << Console::_GREEN << "[NOTICE] " << Console::_RESET
                          << colorCode << message << Console::_RESET << '\n';
            break;
        case ETYPES::LogType::WARNING:
            if (ETYPES::DefaultDebugLevel >= ETYPES::DebugLevel::MEDIUM)
                std::cout << Console::_YELLOW << "[WARNING] " << Console::_RESET
                          << colorCode << message << Console::_RESET << '\n';
            break;
        case ETYPES::LogType::ERROR:
            if (ETYPES::DefaultDebugLevel >= ETYPES::DebugLevel::LOW)
                std::cout << Console::_RED << "[ERROR] " << Console::_RESET
                          << colorCode << message << Console::_RESET << '\n';
            break;
        }
    }
} // namespace lapCore::EUTIL
