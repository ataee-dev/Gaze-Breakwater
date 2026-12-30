cmake_minimum_required(VERSION 3.20)
project(Gaze VERSION 0.4.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
  add_compile_options("$<$<COMPILE_LANGUAGE:C,CXX>:/utf-8>" "$<$<COMPILE_LANGUAGE:CXX>:/bigobj>")
  set(USE_MSVC_RUNTIME_LIBRARY_DLL OFF CACHE BOOL "" FORCE)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
if(MINGW)
  add_link_options(-static -static-libgcc -static-libstdc++ -s)
endif()
set(GAZE_ENGINE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../Gaze-engine" CACHE PATH "Gaze Engine source checkout")
find_package(Gaze 0.6.0 EXACT CONFIG REQUIRED PATHS "${GAZE_ENGINE_ROOT}/cmake" NO_DEFAULT_PATH)
  add_executable(gaze-player src/Player.cpp)
  target_link_libraries(gaze-player PRIVATE Gaze::Runtime)
  set_target_properties(gaze-player PROPERTIES OUTPUT_NAME GazeEngine INSTALL_RPATH "$ORIGIN/lib")
  install(TARGETS gaze-player RUNTIME DESTINATION .)

install(DIRECTORY studio/projects studio/scripts DESTINATION studio)
if(BUNDLED_GLFW AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
  install(DIRECTORY "${GAZE_ENGINE_ROOT}/lib" DESTINATION .)
endif()

add_subdirectory(Aurelia)

include(CTest)
option(GAZE_TEST_AURELIA "Register the optional Aurelia capture test (build Aurelia separately)" OFF)
if(BUILD_TESTING AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
  add_test(NAME caldera-capture COMMAND gaze-player --size 480 270 --quality high
    --seconds 0 --view 1 --capture "${CMAKE_CURRENT_BINARY_DIR}/caldera-test.png"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
  if(GAZE_TEST_AURELIA)
    add_test(NAME aurelia-capture COMMAND Aurelia --size 480 270 --quality high
      --demo --camera 1 --seconds 3 --capture "${CMAKE_CURRENT_BINARY_DIR}/aurelia-test.png"
      WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
  endif()
endif()
