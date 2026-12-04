add_executable(lap_features_smoke features_smoke.cpp)
target_link_libraries(lap_features_smoke PRIVATE lapEngine)
add_test(NAME lap_features_smoke COMMAND lap_features_smoke)

add_executable(lap_project_formats project_formats.cpp)
target_link_libraries(lap_project_formats PRIVATE lapEngine)
add_test(NAME lap_project_formats COMMAND lap_project_formats "${PROJECT_SOURCE_DIR}/examples")
