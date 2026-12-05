cmake_minimum_required(VERSION 3.28)
project(player_physics LANGUAGES CXX)
file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp")
add_executable(player_physics ${GAME_SOURCES})
target_link_libraries(player_physics PRIVATE lapEngine)
target_include_directories(player_physics PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_custom_command(TARGET player_physics POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:player_physics>/assets")
endif()
