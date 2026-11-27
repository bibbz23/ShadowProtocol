# Added from the Lab 9 root CMakeLists.txt, after its engine and SFML targets.
add_subdirectory(src)
add_executable(shadow_protocol main.cpp WorldScene.cpp)
target_compile_features(shadow_protocol PRIVATE cxx_std_17)
target_link_libraries(shadow_protocol PRIVATE shadow_world engine sfml-graphics sfml-window sfml-system)
# Map is copied next to the executable after linking. Rebuild after source changes;
# for map-only edits pass the source map path as a command-line argument.
add_custom_command(TARGET shadow_protocol POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/levels" "$<TARGET_FILE_DIR:shadow_protocol>/shadow_levels"
    VERBATIM)
add_executable(shadow_world_tests tests/world_tests.cpp)
target_link_libraries(shadow_world_tests PRIVATE shadow_world)
add_test(NAME shadow_world_tests COMMAND shadow_world_tests "${CMAKE_CURRENT_SOURCE_DIR}/levels/greybox.txt")
