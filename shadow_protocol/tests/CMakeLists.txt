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
