# Viewer plugins (core · Qt · web · terminal). Each is built only where its srf-viz target exists, so this folder can be added from srf-teleop's own CMakeLists
# (after srf-viz) or straight from an app viewer:
#   add_subdirectory(<srf-teleop>/viz ${CMAKE_CURRENT_BINARY_DIR}/srf_teleop_viz)
# Adding it twice is safe (the target is defined once). The panels only publish cmd_vel_teleop, so they do not link srf_teleop itself.
#
# core/  — 터미널 텔레옵의 화면과 상관없는 모델: 키 → 속도 · 보내기 · 정지 규칙 (srf_teleop::viz_core)
# qt/    — Qt 패널 (srf_teleop::viz_qt)   web/ — 웹 패널 (srf_teleop::viz_web)   tui/ — 터미널 화면 (srf_teleop::viz_tui)   tests/ — 시험
add_compile_definitions(SRF_TELEOP_LANG="${CMAKE_CURRENT_SOURCE_DIR}/../configs/lang")  # 글: 플러그인이 host.add_lang 으로 건넨다

if(TARGET srf_viz::core AND NOT TARGET srf_teleop_viz_core)
  add_library(srf_teleop_viz_core STATIC core/teleop_model.cpp core/teleop_sender.cpp core/teleop_channel.cpp core/teleop_dialog_model.cpp)
  add_library(srf_teleop::viz_core ALIAS srf_teleop_viz_core)
  target_include_directories(srf_teleop_viz_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries(srf_teleop_viz_core PUBLIC srf_viz::core)
  target_compile_options(srf_teleop_viz_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(TARGET srf_viz::qt AND NOT TARGET srf_teleop_viz_qt)
  add_library(srf_teleop_viz_qt STATIC qt/teleop_plugin.cpp)
  add_library(srf_teleop::viz_qt ALIAS srf_teleop_viz_qt)
  set_target_properties(srf_teleop_viz_qt PROPERTIES AUTOMOC ON)
  target_include_directories(srf_teleop_viz_qt PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/qt ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries(srf_teleop_viz_qt PUBLIC srf_viz::qt)
  target_compile_options(srf_teleop_viz_qt PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(TARGET srf_viz::web AND NOT TARGET srf_teleop_viz_web)
  add_library(srf_teleop_viz_web STATIC web/srf_teleop_web_plugins.cpp)
  add_library(srf_teleop::viz_web ALIAS srf_teleop_viz_web)
  target_include_directories(srf_teleop_viz_web PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/web ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries(srf_teleop_viz_web PUBLIC srf_viz::web)
  target_compile_definitions(srf_teleop_viz_web PRIVATE SRF_TELEOP_VIZ_WEB_WWW="${CMAKE_CURRENT_SOURCE_DIR}/../artifacts/viz/web")
  target_compile_options(srf_teleop_viz_web PRIVATE -Wall -Wextra -Wpedantic)
  srf_viz_web_library(srf_teleop_viz_web)  # web/front/*.ts → ../artifacts/viz/web/srf_teleop.js
endif()

if(TARGET srf_viz::tui AND NOT TARGET srf_teleop_viz_tui)
  add_library(srf_teleop_viz_tui STATIC tui/teleop_dialog.cpp tui/teleop_plugin.cpp)
  add_library(srf_teleop::viz_tui ALIAS srf_teleop_viz_tui)
  target_link_libraries(srf_teleop_viz_tui PUBLIC srf_teleop::viz_core srf_viz::tui)
  target_compile_options(srf_teleop_viz_tui PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(SRF_TELEOP_BUILD_TESTS AND TARGET srf_viz::core)
  get_target_property(_srf_teleop_viz_dir srf_viz_core SOURCE_DIR)  # srf-viz 의 시험 틀 (tests/support/check.hpp)
  function(srf_teleop_viz_test name)
    add_executable(${name} ${ARGN})
    target_include_directories(${name} PRIVATE ${_srf_teleop_viz_dir}/tests)
    target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME ${name} COMMAND ${name})
  endfunction()
  if(TARGET srf_teleop_viz_tui AND NOT TARGET srf_teleop_viz_tests)
    srf_teleop_viz_test(srf_teleop_viz_tests tests/test_teleop_core.cpp tests/test_teleop_tui.cpp ${_srf_teleop_viz_dir}/tests/core/main.cpp)
    target_link_libraries(srf_teleop_viz_tests PRIVATE srf_teleop::viz_tui)
  endif()
  if(TARGET srf_teleop_viz_qt AND NOT TARGET srf_teleop_viz_qt_tests)
    srf_teleop_viz_test(srf_teleop_viz_qt_tests tests/test_teleop_qt.cpp)
    target_link_libraries(srf_teleop_viz_qt_tests PRIVATE srf_teleop::viz_qt)
  endif()
  find_program(NODE_EXECUTABLE node)  # 웹 텔레옵의 키 (srf_teleop.js). node 가 없으면 건너뛴다
  if(NODE_EXECUTABLE AND NOT TEST srf_teleop_keys_js)
    add_test(NAME srf_teleop_keys_js COMMAND ${NODE_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_teleop_keys.mjs ${_srf_teleop_viz_dir}/artifacts/web/plugins/util.js)
  endif()
  if(NODE_EXECUTABLE AND TARGET srf_viz_web AND NOT TEST srf_teleop_web)  # 진짜 Chrome 으로: 없으면 건너뛴다
    add_test(NAME srf_teleop_web COMMAND ${NODE_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_teleop_web.mjs $<TARGET_FILE:srf_viz_web> ${_srf_teleop_viz_dir})
    set_tests_properties(srf_teleop_web PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
  endif()
endif()
