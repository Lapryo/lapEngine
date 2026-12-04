include_guard(GLOBAL)
include(FetchContent)

function(fetch_library name repository branch)
    string(TOUPPER "${name}" upper_name)


    FetchContent_Declare(
        ${name}
        GIT_REPOSITORY ${repository}
        GIT_TAG origin/${branch}
        GIT_SHALLOW TRUE
        GIT_SUBMODULES ""
    )

    FetchContent_MakeAvailable(${name})
endfunction()

function(fetch_dependencies)
    # ========================================================
    # Box2D
    # ========================================================
    if(LAP_USE_BOX2D)
    set(BOX2D_SAMPLES OFF)
    set(BOX2D_UNIT_TESTS OFF)
    set(BOX2D_BENCHMARKS OFF)
    set(BOX2D_DOCS OFF)

    FetchContent_Declare(
        box2d
        GIT_REPOSITORY https://github.com/erincatto/box2d.git
        GIT_TAG v3.2.0
        GIT_SHALLOW TRUE
    )

    FetchContent_MakeAvailable(box2d)

    if(NOT TARGET box2d)
        message(FATAL_ERROR "Failed to configure Box2D.")
    endif()

    endif()

    # ========================================================
    # raylib
    # ========================================================
    set(BUILD_EXAMPLES OFF)
    set(BUILD_SHARED_LIBS OFF)

    set(GLFW_BUILD_EXAMPLES OFF)
    set(GLFW_BUILD_TESTS OFF)
    set(GLFW_BUILD_DOCS OFF)
    set(GLFW_INSTALL OFF)

    fetch_library(
        raylib
        https://github.com/raysan5/raylib.git
        master
    )

    # ========================================================
    # cereal
    # ========================================================
    set(JUST_INSTALL_CEREAL ON)
    set(CEREAL_INSTALL OFF)
    set(BUILD_DOC OFF)
    set(BUILD_SANDBOX OFF)
    set(BUILD_TESTS OFF)
    set(SKIP_PORTABILITY_TEST ON)
    set(SKIP_PERFORMANCE_COMPARISON ON)

    fetch_library(
        cereal
        https://github.com/USCiLab/cereal.git
        master
    )

    # ========================================================
    # EnTT
    # ========================================================
    set(ENTT_BUILD_TESTING OFF)
    set(ENTT_BUILD_TESTBED OFF)
    set(ENTT_BUILD_EXAMPLE OFF)
    set(ENTT_BUILD_BENCHMARK OFF)
    set(ENTT_BUILD_LIB OFF)
    set(ENTT_BUILD_SNAPSHOT OFF)
    set(ENTT_BUILD_DOCS OFF)
    set(ENTT_INSTALL OFF)

    fetch_library(
        entt
        https://github.com/skypjack/entt.git
        main
    )

    # ========================================================
    # nlohmann JSON
    # ========================================================
    set(JSON_BuildTests OFF)
    set(JSON_Install OFF)
    set(JSON_CI OFF)
    set(NLOHMANN_JSON_BUILD_MODULES OFF)

    fetch_library(
        nlohmann_json
        https://github.com/nlohmann/json.git
        develop
    )

    if(LAP_INCLUDE_YAML)
        set(FK_YAML_USE_SINGLE_HEADER ON CACHE BOOL "" FORCE)

        fetch_library(
            fkYAML
            https://github.com/fktn-k/fkYAML.git
            develop
        )
    endif()

    # ========================================================
    # Dear ImGui
    # ========================================================
    if(LAP_INCLUDE_IMGUI AND (CMAKE_CONFIGURATION_TYPES OR CMAKE_BUILD_TYPE STREQUAL "Debug"))
        fetch_library(
            imgui
            https://github.com/ocornut/imgui.git
            docking
        )

        FetchContent_GetProperties(imgui)

        add_library(imgui STATIC
            "${imgui_SOURCE_DIR}/imgui.cpp"
            "${imgui_SOURCE_DIR}/imgui_draw.cpp"
            "${imgui_SOURCE_DIR}/imgui_tables.cpp"
            "${imgui_SOURCE_DIR}/imgui_widgets.cpp"
        )

        target_include_directories(imgui PUBLIC
            "${imgui_SOURCE_DIR}"
        )

        # ====================================================
        # rlImGui
        # ====================================================
        fetch_library(
            rlimgui
            https://github.com/raylib-extras/rlImGui.git
            main
        )

        FetchContent_GetProperties(rlimgui)

        add_library(rlimgui STATIC
            "${rlimgui_SOURCE_DIR}/rlImGui.cpp"
        )

        target_include_directories(rlimgui PUBLIC
            "${rlimgui_SOURCE_DIR}"
        )

        target_link_libraries(rlimgui PUBLIC
            raylib
            imgui
        )
    endif()
endfunction()
