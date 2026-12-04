# Added from the Lab 9 root CMakeLists.txt, after its engine and SFML targets.
add_subdirectory(src)
add_executable(shadow_protocol main.cpp WorldScene.cpp GuardEntity.cpp Draw.cpp Audio.cpp)
target_compile_features(shadow_protocol PRIVATE cxx_std_17)
target_link_libraries(shadow_protocol PRIVATE shadow_world engine sfml-graphics sfml-window sfml-system sfml-audio)
# Copy the maps on every game build so map-only edits are picked up.
set(shadow_runtime_directory "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
get_property(shadow_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if (shadow_multi_config)
    string(APPEND shadow_runtime_directory "/$<CONFIG>")
endif()
add_custom_target(shadow_levels
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/levels" "${shadow_runtime_directory}/shadow_levels"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${shadow_runtime_directory}/shadow_assets"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${PROJECT_SOURCE_DIR}/resources/fonts/RobotoMono-Regular.ttf" "${shadow_runtime_directory}/shadow_assets/RobotoMono-Regular.ttf"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${PROJECT_SOURCE_DIR}/resources/audio" "${shadow_runtime_directory}/shadow_assets"
    VERBATIM)
add_dependencies(shadow_protocol shadow_levels)

# Install what main.cpp loads: shadow_levels and shadow_assets beside the exe.
install(TARGETS shadow_protocol RUNTIME DESTINATION .
    CONFIGURATIONS Release COMPONENT game)
install(DIRECTORY levels/ DESTINATION shadow_levels
    CONFIGURATIONS Release COMPONENT game)
install(FILES "${PROJECT_SOURCE_DIR}/resources/fonts/RobotoMono-Regular.ttf"
    DESTINATION shadow_assets CONFIGURATIONS Release COMPONENT game)

add_subdirectory(tests)
