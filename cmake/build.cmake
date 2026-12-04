add_library(lapEngine STATIC
    source/actionmap.cpp
    source/app.cpp
    source/debugger.cpp
    source/eutil.cpp
    source/json/structs/lapcore.cpp
    source/json/structs/raylib.cpp
    source/json/unpacker.cpp
    source/map.cpp
    source/project/deserializer.cpp
    source/project/project.cpp
    source/project/registration/register_elements.cpp
    source/project/registration/register_eutil.cpp
    source/project/registration/register_raylib.cpp
    source/project/unpacker.cpp
    source/scene.cpp
    source/world.cpp
)
add_library(lap::engine ALIAS lapEngine)
target_compile_features(lapEngine PUBLIC cxx_std_20)
set_target_properties(lapEngine PROPERTIES CXX_EXTENSIONS OFF)

target_link_libraries(lapEngine PUBLIC raylib nlohmann_json::nlohmann_json EnTT::EnTT cereal::cereal)
lap_configure_features(lapEngine)

if(APPLE AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(lapEngine PRIVATE "SHELL:-include nlohmann/json.hpp")
endif()

if(LAP_BUILD_EXAMPLES)
    add_subdirectory(examples/blank_window)
    if(LAP_INCLUDE_RENDER_SYSTEM AND LAP_INCLUDE_GUI_SYSTEM)
        add_subdirectory(examples/prefab_children)
    endif()
    if(LAP_INCLUDE_RENDER_SYSTEM AND LAP_INCLUDE_GUI_SYSTEM AND LAP_INCLUDE_PHYSICS_SYSTEM AND LAP_INCLUDE_SCRIPT_SYSTEM AND LAP_INCLUDE_INPUT_SYSTEM)
        add_subdirectory(examples/player_with_physics)
        add_subdirectory(examples/stress_test)
    endif()
endif()

if(LAP_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
