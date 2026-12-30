function(qwen_add_test name)
  add_executable(${name} ${ARGN})
  target_link_libraries(${name} PRIVATE qwen_ui qwen_core Qt6::Test
    Qt6::Network Qt6::Concurrent)
  target_compile_definitions(${name} PRIVATE
    QWEN_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
  qwen_warnings(${name})
  add_test(NAME ${name} COMMAND ${name})
  set_tests_properties(${name} PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

qwen_add_test(qwen_sse_tests test_sse.cpp Check.h)
qwen_add_test(qwen_logs_tests test_logs.cpp Check.h)
qwen_add_test(qwen_store_tests test_store.cpp Check.h)
qwen_add_test(qwen_commands_tests test_commands.cpp Check.h)
qwen_add_test(qwen_client_tests test_client.cpp Check.h MockServer.h)
qwen_add_test(qwen_session_tests test_session.cpp Check.h MockServer.h)
qwen_add_test(qwen_ui_tests test_ui.cpp Check.h)
qwen_add_test(qwen_guard_tests test_guard.cpp Check.h MockServer.h)
qwen_add_test(qwen_agent_tests test_agent.cpp Check.h MockServer.h)
qwen_add_test(qwen_redteam_tests test_redteam.cpp Check.h MockServer.h
  RedTeamSse.h RedTeamSession.h)
qwen_add_test(qwen_loop_tests test_loop.cpp Check.h MockServer.h LoopCases.h)
qwen_add_test(qwen_p1_tests test_p1.cpp Check.h MockServer.h
  P1GuardCases.h P1ToolsCases.h P1ClientCases.h P1SessionCases.h
  P1ShutdownCases.h P1StabilityCases.h P1StabilityTools.h
  P1StabilityClient.h)
qwen_add_test(qwen_client_post_tests test_client_post.cpp Check.h
  MockServer.h)
qwen_add_test(qwen_netdiag_tests test_netdiag.cpp Check.h)
qwen_add_test(qwen_frame_tests test_frame.cpp Check.h)
qwen_add_test(qwen_attach_tests test_attach_excerpt.cpp Check.h)
qwen_add_test(qwen_image_payload_tests test_image_payload.cpp Check.h)

add_executable(qwen_chat_smoke smoke.cpp SmokeData.h SmokeShots.h)
target_link_libraries(qwen_chat_smoke PRIVATE qwen_ui qwen_core)
target_compile_definitions(qwen_chat_smoke PRIVATE
  QWEN_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
qwen_warnings(qwen_chat_smoke)
