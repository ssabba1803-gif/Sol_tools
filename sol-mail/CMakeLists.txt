cmake_minimum_required(VERSION 3.21)
project(sol_mail VERSION 1.5.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(SOL_MAIL_WERROR "Treat compiler warnings as errors" OFF)
option(SOL_MAIL_BLOCK_REMOTE_LLM
  "Block non-local LLM endpoints (company-safe default ON)" ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network Test)
find_package(SQLite3 REQUIRED)

function(sol_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
    if(SOL_MAIL_WERROR)
      target_compile_options(${target} PRIVATE /WX)
    endif()
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra)
    if(SOL_MAIL_WERROR)
      target_compile_options(${target} PRIVATE -Werror)
    endif()
  endif()
endfunction()

add_library(sol_core STATIC
  "src/core/AiChatAction.h" "src/core/AiChatAction.cpp"
  "src/core/AiChatDesc.cpp"
  "src/core/AiClassifyParser.h" "src/core/AiClassifyParser.cpp"
  "src/core/AiClient.h" "src/core/AiClient.cpp"
  "src/core/AiClientParse.cpp" "src/core/AiClientReply.cpp"
  "src/core/AiClientFinish.cpp"
  "src/core/AiPrompts.h" "src/core/AiPrompts.cpp"
  "src/core/AiQueue.h" "src/core/AiQueue.cpp"
  "src/core/AppPaths.h" "src/core/AppPaths.cpp"
  "src/core/AppSettings.h" "src/core/AppSettings.cpp"
  "src/core/AppSettingsSave.cpp"
  "src/core/AttachmentKinds.h" "src/core/AttachmentKinds.cpp"
  "src/core/AttachmentPolicy.h" "src/core/AttachmentPolicy.cpp"
  "src/core/AttachmentPolicyOpen.cpp"
  "src/core/AttachmentVisibility.h" "src/core/AttachmentVisibility.cpp"
  "src/core/AttachmentStore.h" "src/core/AttachmentStore.cpp"
  "src/core/AttachmentSave.h" "src/core/AttachmentSave.cpp"
  "src/core/BackupAttach.h" "src/core/BackupAttach.cpp"
  "src/core/BackupExport.cpp"
  "src/core/BackupImport.cpp"
  "src/core/BackupService.h" "src/core/BackupService.cpp"
  "src/core/BackupSnapshot.cpp"
  "src/core/ClassicOutlookComSource.h"
  "src/core/ClassicOutlookComSource.cpp"
  "src/core/CleanupScan.cpp"
  "src/core/CleanupService.h" "src/core/CleanupService.cpp"
  "src/core/CleanupApply.cpp"
  "src/core/SecretStore.h" "src/core/SecretStore.cpp"
  "src/core/EmlDecode.h" "src/core/EmlDecode.cpp"
  "src/core/EmlFolderSource.h" "src/core/EmlFolderSource.cpp"
  "src/core/EmlHeaders.h" "src/core/EmlHeaders.cpp"
  "src/core/EmlParams.cpp"
  "src/core/EmlParser.h" "src/core/EmlParser.cpp"
  "src/core/EmlParserParts.cpp"
  "src/core/EmlWriter.h" "src/core/EmlWriter.cpp"
  "src/core/ErrorUtil.h"
  "src/core/FetchedImport.h" "src/core/FetchedImport.cpp"
  "src/core/HtmlDark.h" "src/core/HtmlDark.cpp"
  "src/core/HtmlDarkColor.cpp"
  "src/core/HtmlImageFilter.h" "src/core/HtmlImageFilter.cpp"
  "src/core/HtmlImageFilterAttrs.cpp"
  "src/core/HtmlImageFilterDetail.h"
  "src/core/HtmlImageFilterUrl.cpp"
  "src/core/ImapClient.h" "src/core/ImapClient.cpp"
  "src/core/ImapClientIo.cpp" "src/core/ImapClientLiteral.cpp"
  "src/core/ImapClientLogin.cpp" "src/core/ImapClientMail.cpp"
  "src/core/ImapClientReply.cpp" "src/core/ImapClientSearch.cpp"
  "src/core/ImapCommand.h" "src/core/ImapCommand.cpp"
  "src/core/ImapConfig.h" "src/core/ImapConfig.cpp"
  "src/core/ImapParse.h" "src/core/ImapParse.cpp"
  "src/core/ImapParseFetch.cpp" "src/core/ImapParseList.cpp"
  "src/core/ImapRestore.h" "src/core/ImapRestore.cpp"
  "src/core/ImapRestoreCheck.cpp"
  "src/core/ImapRestoreJournal.h" "src/core/ImapRestoreJournal.cpp"
  "src/core/ImapRestoreUtil.h" "src/core/ImapRestoreUtil.cpp"
  "src/core/ImapSource.h" "src/core/ImapSource.cpp"
  "src/core/ImapSourceMailbox.cpp" "src/core/ImapSourceSync.cpp"
  "src/core/ImapSourceRetry.cpp"
  "src/core/ImapSourceRetryReadd.cpp"
  "src/core/ImapTokens.h" "src/core/ImapTokens.cpp"
  "src/core/ImapUtf7.cpp"
  "src/core/LegacyText.h" "src/core/LegacyText.cpp"
  "src/core/ListGrouping.h" "src/core/ListGrouping.cpp"
  "src/core/ListGroupingSender.cpp"
  "src/core/OutlookFetchPolicy.h" "src/core/OutlookFetchPolicy.cpp"
  "src/core/MailDatabase.h"
  "src/core/MailDbAttach.cpp" "src/core/MailDbAttachGroups.cpp"
  "src/core/MailDbBlob.cpp" "src/core/MailDbCleanup.cpp"
  "src/core/MailDbBackup.cpp"
  "src/core/MailDbCleanupTx.cpp"
  "src/core/MailDbFlag.cpp"
  "src/core/MailDbCounts.cpp" "src/core/MailDbMail.cpp"
  "src/core/MailDbMailOps.cpp" "src/core/MailDbMeta.cpp"
  "src/core/MailDbOrganize.cpp" "src/core/MailDbPstKeys.cpp"
  "src/core/MailDbWal.cpp"
  "src/core/MailDbQuery.cpp" "src/core/MailDbReadState.cpp"
  "src/core/MailDbSchema.cpp"
  "src/core/MailDbUtil.h"
  "src/core/MailImporter.h" "src/core/MailImporter.cpp"
  "src/core/MailSource.h" "src/core/MailSource.cpp"
  "src/core/MailSourceFactory.h" "src/core/MailSourceFactory.cpp"
  "src/core/MailTypes.h"
  "src/core/NotifyPolicy.h" "src/core/NotifyPolicy.cpp"
  "src/core/OutlookCom.h" "src/core/OutlookComStub.cpp"
  "src/core/OutlookComStubPstRead.cpp"
  "src/core/PstAttachCount.h" "src/core/PstAttachCount.cpp"
  "src/core/PstBackupJournal.h" "src/core/PstBackupJournal.cpp"
  "src/core/PstBackupRequest.cpp"
  "src/core/PstBackupRun.cpp"
  "src/core/PstBackupService.h" "src/core/PstBackupService.cpp"
  "src/core/PstBackupScope.cpp"
  "src/core/PstImportPort.h" "src/core/PstImportPort.cpp"
  "src/core/PstImportService.h" "src/core/PstImportService.cpp"
  "src/core/PstImportFolders.cpp" "src/core/PstImportLegacy.cpp"
  "src/core/PstImportReport.cpp"
  "src/core/PstImportRun.cpp"
  "src/core/PstPath.h" "src/core/PstPath.cpp"
  "src/core/PstPort.h"
  "src/core/PstTypes.h" "src/core/PstTypes.cpp"
  "src/core/RemoteImagePolicy.h" "src/core/RemoteImagePolicy.cpp"
  "src/core/SchedulePhrase.h" "src/core/SchedulePhrase.cpp"
  "src/core/SchedulePhraseHelp.h" "src/core/SchedulePhraseHelp.cpp"
  "src/core/SchedulePolicy.h" "src/core/SchedulePolicy.cpp"
  "src/core/ScheduleTaskApply.cpp"
  "src/core/SearchQuery.h" "src/core/SearchQuery.cpp"
  "src/core/Sha256.h" "src/core/Sha256.cpp"
  "src/core/WindowFrameGeom.h" "src/core/WindowFrameGeom.cpp"
  "src/core/TextUtil.h" "src/core/TextUtil.cpp"
  "src/core/UrlPolicy.h" "src/core/UrlPolicy.cpp"
)
if(WIN32)
  target_sources(sol_core PRIVATE
    "src/core/SecretStoreWin.cpp"
    "src/core/OutlookComWin.cpp"
    "src/core/OutlookComWinAttach.cpp"
    "src/core/OutlookComWinCore.cpp"
    "src/core/OutlookComWinFetch.cpp"
    "src/core/OutlookComWinFolder.cpp"
    "src/core/OutlookComWinParts.cpp"
    "src/core/OutlookComWinPriv.h"
    "src/core/OutlookComWinPst.h"
    "src/core/OutlookComWinPst.cpp"
    "src/core/OutlookComWinPstCopy.cpp"
    "src/core/OutlookComWinPstError.cpp"
    "src/core/OutlookComWinPstOpen.cpp"
    "src/core/OutlookComWinPstReadOpen.cpp"
    "src/core/OutlookComWinPstScan.cpp"
    "src/core/OutlookComWinPstStore.cpp"
    "src/core/OutlookComWinPstRead.h"
    "src/core/OutlookComWinPstRead.cpp"
    "src/core/OutlookComWinPstReadFold.cpp"
    "src/core/OutlookComWinPstReadMail.cpp"
    "src/core/OutlookComWinPstReadAttach.cpp"
    "src/core/OutlookComWinTime.cpp"
  )
endif()
target_include_directories(sol_core PUBLIC src)
if(SOL_MAIL_BLOCK_REMOTE_LLM)
  target_compile_definitions(sol_core PUBLIC SOL_MAIL_BLOCK_REMOTE_LLM)
endif()
target_link_libraries(sol_core PUBLIC Qt6::Core Qt6::Gui Qt6::Network
  SQLite::SQLite3)
if(WIN32)
  target_link_libraries(sol_core PUBLIC crypt32 shell32)
endif()
sol_warnings(sol_core)

add_library(sol_ui STATIC
  "src/ui/AiChatDrawer.h" "src/ui/AiChatDrawer.cpp"
  "src/ui/AiChatDrawerChat.cpp" "src/ui/AiChatDrawerAction.cpp"
  "src/ui/AiChatDrawerCard.cpp"
  "src/ui/AiChatDrawerTarget.cpp"
  "src/ui/AttachmentPanel.h" "src/ui/AttachmentPanel.cpp"
  "src/ui/AttachmentPanelChips.cpp" "src/ui/AttachmentPanelSave.cpp"
  "src/ui/AttachmentPanelView.cpp"
  "src/ui/CleanupDialog.h" "src/ui/CleanupDialog.cpp"
  "src/ui/FolderSidebar.h" "src/ui/FolderSidebar.cpp"
  "src/ui/FolderSidebarFill.cpp" "src/ui/FolderSidebarServer.cpp"
  "src/ui/IconLoader.h" "src/ui/IconLoader.cpp"
  "src/ui/MailListDelegate.h" "src/ui/MailListDelegate.cpp"
  "src/ui/MailListFlag.h" "src/ui/MailListFlag.cpp"
  "src/ui/MailListView.h" "src/ui/MailListView.cpp"
  "src/ui/MailListViewNav.cpp" "src/ui/MailListViewQuery.cpp"
  "src/ui/MailListViewFlag.cpp"
  "src/ui/MailListText.h" "src/ui/MailListText.cpp"
  "src/ui/MailListColors.h" "src/ui/MailListColors.cpp"
  "src/ui/MailPopupWindow.h" "src/ui/MailPopupWindow.cpp"
  "src/ui/MailPreview.h" "src/ui/MailPreview.cpp"
  "src/ui/MailPreviewRender.cpp" "src/ui/MailPreviewSet.cpp"
  "src/ui/MailPreviewFlag.cpp"
  "src/ui/MailTextBrowser.h" "src/ui/MailTextBrowser.cpp"
  "src/ui/PstBackupDialog.h" "src/ui/PstBackupDialog.cpp"
  "src/ui/PstBackupDialogRun.cpp"
  "src/ui/PstImportDialog.h" "src/ui/PstImportDialog.cpp"
  "src/ui/PstImportDialogRun.cpp" "src/ui/PstImportDialogDone.cpp"
  "src/ui/MainWindow.h"
  "src/ui/MainWindow.cpp" "src/ui/MainWindowAccount.cpp"
  "src/ui/MainWindowAiChat.cpp" "src/ui/MainWindowAiChatAction.cpp"
  "src/ui/MainWindowFlag.cpp"
  "src/ui/MainWindowBackup.cpp" "src/ui/MainWindowBackupAsync.cpp"
  "src/ui/MainWindowBuild.cpp" "src/ui/MainWindowTop.cpp"
  "src/ui/MainWindowImages.cpp" "src/ui/MainWindowList.cpp"
  "src/ui/MainWindowOutlook.cpp" "src/ui/MainWindowSyncDone.cpp"
  "src/ui/MainWindowPst.cpp"
  "src/ui/MainWindowLlm.cpp" "src/ui/MainWindowNotify.cpp"
  "src/ui/MainWindowKeys.cpp" "src/ui/MainWindowOrganize.cpp"
  "src/ui/MainWindowNaver.cpp"
  "src/ui/MainWindowPreview.cpp" "src/ui/MainWindowSettings.cpp"
  "src/ui/MainWindowSearch.cpp" "src/ui/MainWindowState.cpp"
  "src/ui/MainWindowWire.cpp"
  "src/ui/NaverImapPanel.h" "src/ui/NaverImapPanel.cpp"
  "src/ui/SettingsDrawer.h" "src/ui/SettingsDrawer.cpp"
  "src/ui/SettingsDrawerAccount.cpp" "src/ui/SettingsDrawerBackup.cpp"
  "src/ui/SettingsDrawerData.cpp" "src/ui/SettingsDrawerLlm.cpp"
  "src/ui/Theme.h" "src/ui/Theme.cpp"
  "src/ui/ThemeDrawer.cpp" "src/ui/ThemeMail.cpp"
  "src/ui/WindowFrameNative.h" "src/ui/WindowFrameNative.cpp"
  "src/ui/WindowFrameWin32.cpp" "src/ui/WindowFrameHit.cpp"
  "src/ui/WindowFrameMax.cpp"
  "src/ui/WindowFrameWinUtil.h"
  "src/ui/ToggleSwitch.h" "src/ui/ToggleSwitch.cpp"
  resources/sol_mail.qrc
)
target_include_directories(sol_ui PUBLIC src)
target_link_libraries(sol_ui PUBLIC sol_core Qt6::Widgets Qt6::Gui)
if(WIN32)
  target_link_libraries(sol_ui PRIVATE dwmapi user32)
endif()
sol_warnings(sol_ui)

qt_add_executable(sol-mail src/app/main.cpp src/app/CliRunner.h
  src/app/CliParse.cpp src/app/CliRunner.cpp)
target_link_libraries(sol-mail PRIVATE sol_ui sol_core)
sol_warnings(sol-mail)
if(WIN32)
  set_target_properties(sol-mail PROPERTIES WIN32_EXECUTABLE TRUE)
  configure_file(resources/sol_mail.rc.in
    ${CMAKE_CURRENT_BINARY_DIR}/sol_mail.rc @ONLY)
  target_sources(sol-mail PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/sol_mail.rc)
endif()
if(UNIX AND NOT APPLE)
  set_target_properties(sol-mail PROPERTIES
    BUILD_RPATH "\$ORIGIN/lib" INSTALL_RPATH "\$ORIGIN/lib")
  target_link_options(sol-mail PRIVATE "-Wl,--disable-new-dtags")
endif()

enable_testing()
add_subdirectory(tests)
