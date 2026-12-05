include_guard(GLOBAL)
include(FetchContent)

function(fetch_library name repository branch)
    string(TOUPPER "${name}" upper_name)

    set(LAP_${upper_name}_REVISION "origin/${branch}" CACHE STRING "Git revision for ${name} (commit or tag recommended)")
    FetchContent_Declare(
        ${name}
        GIT_REPOSITORY ${repository}
        GIT_TAG ${LAP_${upper_name}_REVISION}
        GIT_SHALLOW FALSE
        GIT_SUBMODULES ""
    )

    FetchContent_MakeAvailable(${name})
endfunction()

function(fetch_dependencies)
    # ========================================================
    # Box2D
    # ========================================================
    if(LAP_USE_BOX2D)
        header("DOWNLOADING BOX2D")
        set(BOX2D_SAMPLES OFF)
        set(BOX2D_UNIT_TESTS OFF)
        set(BOX2D_BENCHMARKS OFF)
        set(BOX2D_DOCS OFF)

        set(LAP_BOX2D_REVISION "v3.2.0" CACHE STRING "Box2D Git revision")
        FetchContent_Declare(
            box2d
            GIT_REPOSITORY https://github.com/erincatto/box2d.git
            GIT_TAG ${LAP_BOX2D_REVISION}
            GIT_SHALLOW FALSE
        )

        FetchContent_MakeAvailable(box2d)

        if(NOT TARGET box2d)
            message(FATAL_ERROR "Failed to configure Box2D.")
        endif()
    endif()

    # ========================================================
    # raylib
    # ========================================================
    header("DOWNLOADING RAYLIB")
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
    header("DOWNLOADING CEREAL")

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
    header("DOWNLOADING ENTT")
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
    # RapidYAML (both JSON and YAML)
    # ========================================================
    header("DOWNLOADING RAPIDYAML")
    set(RYML_DEFAULT_CALLBACK_USES_EXCEPTIONS ON CACHE BOOL "" FORCE)
    set(RYML_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(RYML_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
    set(LAP_RYML_REVISION "v0.11.1" CACHE STRING "RapidYAML Git revision")
    FetchContent_Declare(ryml
        GIT_REPOSITORY https://github.com/biojppm/rapidyaml.git
        GIT_TAG ${LAP_RYML_REVISION}
        GIT_SHALLOW FALSE
        GIT_SUBMODULES_RECURSE TRUE
    )
    FetchContent_MakeAvailable(ryml)

    # ========================================================
    # Dear ImGui
    # ========================================================
    if(LAP_INCLUDE_IMGUI AND(CMAKE_CONFIGURATION_TYPES OR CMAKE_BUILD_TYPE STREQUAL "Debug"))
        header("DOWNLOADING IMGUI")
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
        header("DOWNLOADING RLIMGUI")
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
