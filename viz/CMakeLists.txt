# Viewer plugins (core · Qt · web · terminal). Built only where srf_viz::web exists, so this folder can be added from srf-tf's own CMakeLists
# (after srf-viz) or straight from an app viewer:
#   add_subdirectory(<srf-tf>/viz ${CMAKE_CURRENT_BINARY_DIR}/srf_tf_viz)
# Adding it twice is safe (the target is defined once). The display only reads topics, so it does not link srf_tf itself.
#
# core/  — Qt · 터미널이 같이 쓰는 화면과 상관없는 모델 · 글 규칙 (srf_tf::viz_core)
# qt/    — Qt 패널 (srf_tf::viz_qt)   web/ — 웹 패널 (srf_tf::viz_web)   tui/ — 터미널 화면 (srf_tf::viz_tui)   tests/ — 시험
add_compile_definitions(SRF_TF_LANG="${CMAKE_CURRENT_SOURCE_DIR}/../configs/lang")  # 글: 플러그인이 host.add_lang 으로 건넨다

if(TARGET srf_viz::core AND NOT TARGET srf_tf_viz_core)
  add_library(srf_tf_viz_core STATIC core/frame_tree.cpp)
  add_library(srf_tf::viz_core ALIAS srf_tf_viz_core)
  target_include_directories(srf_tf_viz_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries(srf_tf_viz_core PUBLIC srf_viz::core)
  target_compile_options(srf_tf_viz_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(TARGET srf_viz::qt AND TARGET srf_tf_viz_core AND NOT TARGET srf_tf_viz_qt)
  add_library(srf_tf_viz_qt STATIC qt/tf_plugin.cpp)
  add_library(srf_tf::viz_qt ALIAS srf_tf_viz_qt)
  set_target_properties(srf_tf_viz_qt PROPERTIES AUTOMOC ON)
  target_include_directories(srf_tf_viz_qt PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/qt)
  target_link_libraries(srf_tf_viz_qt PUBLIC srf_viz::qt srf_tf::viz_core)
  target_compile_options(srf_tf_viz_qt PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(TARGET srf_viz::web AND NOT TARGET srf_tf_viz_web)
  add_library(srf_tf_viz_web STATIC web/srf_tf_web_plugins.cpp)
  add_library(srf_tf::viz_web ALIAS srf_tf_viz_web)
  target_include_directories(srf_tf_viz_web PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/web)
  target_link_libraries(srf_tf_viz_web PUBLIC srf_viz::web)
  target_compile_definitions(srf_tf_viz_web PRIVATE SRF_TF_VIZ_WEB_WWW="${CMAKE_CURRENT_SOURCE_DIR}/../artifacts/viz/web")
  target_compile_options(srf_tf_viz_web PRIVATE -Wall -Wextra -Wpedantic)
  srf_viz_web_library(srf_tf_viz_web)  # web/front/*.ts → ../artifacts/viz/web/srf_tf.js
  find_program(NODE_EXECUTABLE node)
  if(SRF_TF_VIZ_BUILD_TESTS AND NODE_EXECUTABLE)  # TypeScript 를 바로 읽는 node (22.18 부터)
    get_target_property(_srf_tf_viz_dir srf_viz_web_core SOURCE_DIR)
    add_test(NAME srf_tf_viz_web_draws COMMAND ${NODE_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_web.mjs ${_srf_tf_viz_dir})
  endif()
endif()

if(TARGET srf_viz::tui AND TARGET srf_tf_viz_core AND NOT TARGET srf_tf_viz_tui)
  add_library(srf_tf_viz_tui STATIC tui/frames_page.cpp tui/frames_plugin.cpp)
  add_library(srf_tf::viz_tui ALIAS srf_tf_viz_tui)
  target_link_libraries(srf_tf_viz_tui PUBLIC srf_tf::viz_core srf_viz::tui)
  target_compile_options(srf_tf_viz_tui PRIVATE -Wall -Wextra -Wpedantic)
  if(SRF_TF_VIZ_BUILD_TESTS)
    get_target_property(_srf_tf_viz_engine_dir srf_engine SOURCE_DIR)  # 엔진 시험 틀 (srf-engine/tests)
    add_executable(srf_tf_viz_tests tests/test_frames.cpp ${_srf_tf_viz_engine_dir}/tests/test_main.cpp)
    target_include_directories(srf_tf_viz_tests PRIVATE ${_srf_tf_viz_engine_dir}/tests)
    target_link_libraries(srf_tf_viz_tests PRIVATE srf_tf::viz_tui)
    target_compile_options(srf_tf_viz_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME srf_tf_viz_tests COMMAND srf_tf_viz_tests)
  endif()
endif()
