cmake_minimum_required(VERSION 3.25)
project(srf_tf VERSION 0.0.1 LANGUAGES CXX)

# A parent's SRF_BUILD_TESTS (e.g. an app that turns tests off before add_subdirectory) decides the default.
set(_srf_tf_tests_default ${PROJECT_IS_TOP_LEVEL})
if(NOT PROJECT_IS_TOP_LEVEL AND DEFINED SRF_BUILD_TESTS)
  set(_srf_tf_tests_default ${SRF_BUILD_TESTS})
endif()

# srf_engine::srf_engine comes from the parent project, or from a srf-engine checkout (default: next to this repo).
if(NOT TARGET srf_engine::srf_engine)
  set(SRF_ENGINE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../srf-engine" CACHE PATH "srf-engine checkout (fetched from GitHub when missing)")
  set(SRF_ENGINE_GIT_TAG "main" CACHE STRING "srf-engine branch or tag to fetch when there is no checkout")
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
  set(SRF_BUILD_TESTS OFF)
  set(SRF_BUILD_BENCH OFF)
  if(EXISTS "${SRF_ENGINE_DIR}/CMakeLists.txt")
    add_subdirectory(${SRF_ENGINE_DIR} srf_engine_build)
  else()  # not next to this repo: fetch it once on the first configure
    include(FetchContent)
    FetchContent_Declare(srf_engine GIT_REPOSITORY https://github.com/dooboostore-robotics/srf-engine.git GIT_TAG ${SRF_ENGINE_GIT_TAG} GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(srf_engine)
  endif()
endif()


option(SRF_TF_BUILD_TESTS "Build srf_tf tests" ${_srf_tf_tests_default})

# TF: the Buffer (frame tree + history), listener and broadcasters on tf / tf_static, and the nodes
# robot_state_publisher (URDF → TF) and tf_echo.
add_library(srf_tf STATIC
  src/buffer.cpp
  src/robot_body.cpp
  src/tf_topics.cpp
  src/nodes/robot_state_publisher_node.cpp
  src/nodes/tf_echo_node.cpp
)
add_library(srf_tf::srf_tf ALIAS srf_tf)
target_include_directories(srf_tf PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_link_libraries(srf_tf PUBLIC srf_engine::srf_engine)
target_compile_options(srf_tf PRIVATE -Wall -Wextra -Wpedantic)

if(SRF_TF_BUILD_TESTS)
  get_target_property(SRF_ENGINE_SOURCE_DIR srf_engine SOURCE_DIR)  # the engine's test framework (srf-engine/tests)
  enable_testing()
  add_executable(srf_tf_tests
    tests/test_tf.cpp
    tests/test_robot_body.cpp
    tests/test_robot_state_publisher.cpp
    tests/test_tf_echo.cpp
    tests/test_tf_viz.cpp
    ${SRF_ENGINE_SOURCE_DIR}/tests/test_main.cpp)
  target_include_directories(srf_tf_tests PRIVATE ${SRF_ENGINE_SOURCE_DIR}/tests ${CMAKE_CURRENT_SOURCE_DIR}/viz/core)
  target_link_libraries(srf_tf_tests PRIVATE srf_tf::srf_tf)
  target_compile_options(srf_tf_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME srf_tf_tests COMMAND srf_tf_tests)
endif()

# Viewer plugin (optional): built only when srf_viz::web exists (srf-viz added before this library).
# App viewers built elsewhere add viz/ themselves, like srf-nav's viz/.
add_subdirectory(viz)

install(TARGETS srf_tf ARCHIVE DESTINATION lib)
install(DIRECTORY include/ DESTINATION include)
