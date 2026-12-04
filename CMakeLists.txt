cmake_minimum_required(VERSION 3.22)
project(ShadowProtocol LANGUAGES C CXX)
# Older bundled dependencies use pre-3.5 CMake policies.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "Compatibility for bundled dependencies")
# Require modern C++
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#### Setup Directories ####
#Main output directory
SET(OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/")
# Ouput all DLLs from all libs into main build folder
SET(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${OUTPUT_DIRECTORY})

#### Add External Dependencies ####
# Static libs so the Windows build has no SFML DLLs to ship beside the exe.
option(SHADOW_STATIC_DEPS "Link SFML and Box2D statically" ${WIN32})
if (SHADOW_STATIC_DEPS)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
endif()

add_subdirectory("lib/SFML")
set(SFML_INCS "lib/SFML/include")


set(BOX2D_BUILD_TESTBED OFF CACHE BOOL "Build Box2D testbed")
set(BOX2D_BUILD_UNIT_TESTS OFF CACHE BOOL "Build Box2D tests")
add_subdirectory("lib/box2d")
set(B2D_INCS "lib/box2d/include")



#### Engine ####
add_library(engine STATIC engine/game_system.cpp 
                        engine/renderer.cpp 
                        engine/ecm.cpp
                        engine/physics.cpp)
target_include_directories(engine PUBLIC engine ${SFML_INCS} ${B2D_INCS})
target_link_libraries(engine sfml-graphics box2d)

option(SHADOW_BUILD_LAB_DEMO "Build the original Lab 9 demonstration" OFF)
if(SHADOW_BUILD_LAB_DEMO)
#### level system ####
add_library(tile_level STATIC tile_level_loader/level_system.cpp)
target_include_directories(tile_level INTERFACE tile_level_loader)
target_link_libraries(tile_level sfml-graphics)

#### executable ####
add_executable(ai_decision 
    main.cpp 
    scenes.cpp
    ctrl_cmps.cpp
    ai_cmps.cpp
    graphics_cmps.cpp
    astar.cpp
    states.cpp
    decision_tree.cpp)
target_include_directories(ai_decision PRIVATE ${SFML_INCS} engine tile_level_loader)
target_link_libraries(ai_decision sfml-graphics engine tile_level)
set_target_properties(ai_decision 
    PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY
    ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/$(Configuration)
)
add_custom_target(copy_resources ALL COMMAND ${CMAKE_COMMAND} 
  -E copy_directory
    "${PROJECT_SOURCE_DIR}/resources"
    ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/resources
)
add_dependencies(ai_decision copy_resources)
endif()

# Shadow Protocol - P1
include(CTest)
add_subdirectory(shadow_protocol)

#### Packaging ####
# NSIS writes the uninstaller and the Add/Remove Programs entry itself.
# Install into the build folder so the install target can't write to Program Files.
set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/install")
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/installer")
set(CPACK_PACKAGE_NAME "Shadow Protocol")
set(CPACK_PACKAGE_VENDOR "Shadow Protocol Team")
set(CPACK_PACKAGE_VERSION "1.0.0")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Top-down stealth game")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "Shadow Protocol")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE.txt")
set(CPACK_PACKAGE_EXECUTABLES "shadow_protocol" "Shadow Protocol")
set(CPACK_CREATE_DESKTOP_LINKS "shadow_protocol")
set(CPACK_NSIS_PACKAGE_NAME "Shadow Protocol")
set(CPACK_NSIS_DISPLAY_NAME "Shadow Protocol")
set(CPACK_NSIS_INSTALLED_ICON_NAME "shadow_protocol.exe")
set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
set(CPACK_NSIS_MODIFY_PATH OFF)
if (WIN32)
    set(CPACK_GENERATOR "NSIS;ZIP")
    set(CPACK_PACKAGE_FILE_NAME "ShadowProtocol-${CPACK_PACKAGE_VERSION}-win64")
else()
    set(CPACK_GENERATOR "ZIP")
    set(CPACK_PACKAGE_FILE_NAME "ShadowProtocol-${CPACK_PACKAGE_VERSION}")
endif()
# Only package the game, not SFML and Box2D's own install rules.
set(CPACK_COMPONENTS_ALL game)
set(CPACK_COMPONENTS_GROUPING ALL_COMPONENTS_IN_ONE)
set(CPACK_ARCHIVE_COMPONENT_INSTALL ON)
set(CPACK_NSIS_COMPONENT_INSTALL ON)
# Tag the MSVC runtime as part of the game, or CPack filters it back out.
set(CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS_SKIP TRUE)
include(InstallRequiredSystemLibraries)
if (CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS)
    install(PROGRAMS ${CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS}
        DESTINATION . CONFIGURATIONS Release COMPONENT game)
endif()
include(CPack)

