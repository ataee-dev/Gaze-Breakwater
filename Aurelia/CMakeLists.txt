add_executable(Aurelia EXCLUDE_FROM_ALL Strada.cpp Simulation.cpp Audio.cpp)
target_link_libraries(Aurelia PRIVATE gaze_render gaze_runtime)
target_compile_definitions(Aurelia PRIVATE AURELIA_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
set_target_properties(Aurelia PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
add_custom_target(aurelia-car
    COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_SOURCE_DIR}/Import458.cmake"
    VERBATIM)
add_dependencies(Aurelia aurelia-car)
