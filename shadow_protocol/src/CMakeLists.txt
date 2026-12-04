add_library(shadow_world STATIC World.cpp Mission.cpp PlayerFeedback.cpp Security.cpp Guard.cpp Score.cpp)
target_include_directories(shadow_world PUBLIC "${CMAKE_CURRENT_LIST_DIR}/../include")
target_compile_features(shadow_world PUBLIC cxx_std_17)
set_target_properties(shadow_world PROPERTIES CXX_EXTENSIONS OFF)
