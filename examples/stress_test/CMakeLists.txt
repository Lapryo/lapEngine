cmake_minimum_required(VERSION 3.28)
project(stress_test LANGUAGES CXX)
file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp")
add_executable(stress_test ${GAME_SOURCES})
target_link_libraries(stress_test PRIVATE lapEngine)
target_include_directories(stress_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_custom_command(TARGET stress_test POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:stress_test>/assets")
endif()
