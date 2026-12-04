if (CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    cmake_minimum_required(VERSION 3.16)
    project(ShadowWorldTests LANGUAGES CXX)
    enable_testing()
    add_subdirectory(../src shadow_world_build)
endif()

add_executable(shadow_world_tests world_tests.cpp)
target_link_libraries(shadow_world_tests PRIVATE shadow_world)
add_test(NAME shadow_world_tests COMMAND shadow_world_tests "${CMAKE_CURRENT_SOURCE_DIR}/p1_world.txt")

add_executable(shadow_mission_tests mission_tests.cpp)
target_link_libraries(shadow_mission_tests PRIVATE shadow_world)
add_test(NAME shadow_mission_tests COMMAND shadow_mission_tests
    "${CMAKE_CURRENT_SOURCE_DIR}/../levels/greybox.txt" "${CMAKE_CURRENT_SOURCE_DIR}/p1_world.txt")

add_executable(shadow_level_tests level_tests.cpp)
target_link_libraries(shadow_level_tests PRIVATE shadow_world)
add_test(NAME shadow_level_tests COMMAND shadow_level_tests "${CMAKE_CURRENT_SOURCE_DIR}/../levels")

if (TARGET engine)
    add_executable(shadow_scene_tests scene_tests.cpp ../WorldScene.cpp ../GuardEntity.cpp ../Draw.cpp ../Audio.cpp)
    target_link_libraries(shadow_scene_tests PRIVATE shadow_world engine sfml-graphics sfml-window sfml-system sfml-audio)
    add_test(NAME shadow_scene_tests COMMAND shadow_scene_tests "${CMAKE_CURRENT_SOURCE_DIR}/../levels")
endif()

add_executable(shadow_feedback_tests feedback_tests.cpp)
target_link_libraries(shadow_feedback_tests PRIVATE shadow_world)
add_test(NAME shadow_feedback_tests COMMAND shadow_feedback_tests "${CMAKE_CURRENT_SOURCE_DIR}/../levels")

add_executable(shadow_score_tests score_tests.cpp)
target_link_libraries(shadow_score_tests PRIVATE shadow_world)
add_test(NAME shadow_score_tests COMMAND shadow_score_tests)

add_executable(shadow_security_tests security_tests.cpp)
target_link_libraries(shadow_security_tests PRIVATE shadow_world)
add_test(NAME shadow_security_tests COMMAND shadow_security_tests "${CMAKE_CURRENT_SOURCE_DIR}/../levels")

# Skipped by the headless test build, which has no SFML.
if (TARGET sfml-audio)
    add_executable(shadow_audio_tests audio_tests.cpp ../Audio.cpp)
    target_link_libraries(shadow_audio_tests PRIVATE sfml-audio sfml-system)
    add_test(NAME shadow_audio_tests COMMAND shadow_audio_tests)
endif()
