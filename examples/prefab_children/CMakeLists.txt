cmake_minimum_required(VERSION 3.28)
project(prefab_children LANGUAGES CXX)
file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp")
add_executable(prefab_children ${GAME_SOURCES})
target_link_libraries(prefab_children PRIVATE lapEngine)
target_include_directories(prefab_children PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_custom_command(TARGET prefab_children POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:prefab_children>/assets")
endif()
