function(sol_add_test name)
  add_executable(${name} ${ARGN})
  target_link_libraries(${name} PRIVATE sol_ui sol_core Qt6::Test
    Qt6::Network)
  target_compile_definitions(${name} PRIVATE
    SOL_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
    SOL_BINARY_DIR="${CMAKE_BINARY_DIR}")
  sol_warnings(${name})
  add_test(NAME ${name} COMMAND ${name})
  set_tests_properties(${name} PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

sol_add_test(sol_eml_tests test_eml.cpp test_eml_charset.cpp Check.h
  SampleMails.h SampleEml.h SampleBodies.h)
sol_add_test(sol_store_tests test_store.cpp Check.h StoreFixture.h)
sol_add_test(sol_backup_tests test_backup.cpp test_backup_cli.cpp
  test_backup_compressed.cpp test_backup_resilience.cpp
  test_backup_cancel_fail.cpp test_backup_checkpoint.cpp
  test_backup_export_verify.cpp test_backup_export_short.cpp
  test_backup_batch.cpp Check.h
  BackupFixture.h ExportVerifyFixture.h SampleMails.h SampleEml.h
  SampleBodies.h)
sol_add_test(sol_cleanup_tests test_cleanup.cpp test_cleanup_tx.cpp
  test_cleanup_attach_delete.cpp Check.h CleanupFixture.h)
sol_add_test(sol_ai_tests test_ai.cpp test_ai_client.cpp test_ai_queue.cpp
  test_ai_redirect.cpp Check.h MockServer.h)
sol_add_test(sol_list_tests test_list.cpp Check.h)
sol_add_test(sol_imap_tests test_imap.cpp test_imap_parse.cpp
  test_imap_parse2.cpp test_imap_util.cpp test_imap_journal.cpp
  test_imap_client.cpp test_imap_client2.cpp test_imap_source.cpp
  test_imap_restore.cpp test_imap_restore2.cpp test_imap_roundtrip.cpp
  test_imap_robust.cpp test_imap_restore3.cpp
  test_imap_retry.cpp test_imap_retry_persist.cpp
  ImapTestUtil.h ImapRestoreTestUtil.h FakeImapServer.h
  FakeImapServer.cpp FakeImapServerConn.cpp FakeImapServerProto.cpp
  FakeImapServerProto2.cpp FakeImapServerAppend.cpp
  FakeImapServerHeader.cpp Check.h)
sol_add_test(sol_naver_window_tests test_naver_window.cpp
  test_naver_checkpoint.cpp test_sync_local_fail.cpp
  test_sync_begin_fail.cpp test_sync_commit_fail.cpp
  ImapTestUtil.h SyncTestUtil.h Check.h FakeImapServer.h
  FakeImapServer.cpp FakeImapServerConn.cpp
  FakeImapServerProto.cpp FakeImapServerProto2.cpp
  FakeImapServerAppend.cpp FakeImapServerHeader.cpp)
sol_add_test(sol_schedule_tests test_schedule.cpp Check.h)
sol_add_test(sol_notify_tests test_notify.cpp Check.h)
sol_add_test(sol_ui_tests test_ui.cpp test_naver_ui.cpp test_render.cpp
  Check.h SampleBodies.h)
sol_add_test(sol_window_tests test_window.cpp test_window_cleanup.cpp
  test_window_ui.cpp test_window_organize.cpp test_window_select.cpp
  test_window_saveall.cpp
  Check.h WindowFixture.h OrganizeUtil.h)
sol_add_test(sol_p1_mail_tests test_p1_mail.cpp test_p1_settings.cpp
  Check.h)
sol_add_test(sol_attach_tests test_attach_visibility.cpp Check.h)
sol_add_test(sol_security_tests test_security.cpp test_security_filter.cpp
  test_security_attach.cpp test_security_ui.cpp test_security_db.cpp
  test_security_wal.cpp Check.h)
sol_add_test(sol_organize_tests test_organize.cpp test_save_all.cpp
  test_panel_save.cpp Check.h StoreFixture.h)
sol_add_test(sol_pst_import_tests test_pst_import.cpp test_pst_import_errors.cpp
  test_pst_import_partial.cpp test_pst_attach_count.cpp test_pst_import_ui.cpp
  test_pst_import_same_name.cpp test_pst_import_legacy.cpp
  FakePstReadPort.h Check.h)
sol_add_test(sol_chat_tests test_chat.cpp Check.h MockServer.h
  MockReplies.h)
sol_add_test(sol_aichat_tests test_aichat.cpp test_aichat_prompt.cpp
  test_aichat_db.cpp Check.h StoreFixture.h)
sol_add_test(sol_aichat_ui_tests test_aichat_ui.cpp test_aichat_ui_flag.cpp
  test_aichat_ui_flow.cpp test_aichat_ui_flow2.cpp test_aichat_ui_pin.cpp
  AiChatUiUtil.h Check.h WindowFixture.h
  MockServer.h MockReplies.h)
sol_add_test(sol_frame_tests test_frame.cpp Check.h)
sol_add_test(sol_outlook_tests test_outlook.cpp Check.h BackupFixture.h
  SampleMails.h)
sol_add_test(sol_pst_tests test_pst_backup.cpp test_pst_backup_errors.cpp
  test_pst_backup_cancel.cpp test_pst_backup_journal.cpp
  test_pst_backup_ui.cpp FakePstPort.h
  PstTestUtil.h Check.h)
add_dependencies(sol_backup_tests sol-mail)

add_executable(sol_mail_smoke smoke.cpp SmokeUtil.h SmokeUtil.cpp
  SmokeShots.h SmokeShots.cpp SmokeShotsV14.cpp SmokeShotsV15.cpp Check.h
  SampleMails.h
  SampleEml.h SampleBodies.h)
target_link_libraries(sol_mail_smoke PRIVATE sol_ui sol_core)
target_compile_definitions(sol_mail_smoke PRIVATE
  SOL_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
sol_warnings(sol_mail_smoke)
