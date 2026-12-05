cmake_minimum_required(VERSION 3.28)
project(blank_window LANGUAGES CXX)
file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp")
add_executable(blank_window ${GAME_SOURCES})
target_link_libraries(blank_window PRIVATE lapEngine)
target_include_directories(blank_window PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_custom_command(TARGET blank_window POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:blank_window>/assets")
endif()
