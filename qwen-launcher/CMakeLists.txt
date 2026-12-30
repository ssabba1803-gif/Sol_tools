cmake_minimum_required(VERSION 3.21)
project(qwen_launcher VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(QWEN_LAUNCHER_WERROR "Treat compiler warnings as errors" OFF)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network Test Concurrent)

function(qwen_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
    if(QWEN_LAUNCHER_WERROR)
      target_compile_options(${target} PRIVATE /WX)
    endif()
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra)
    if(QWEN_LAUNCHER_WERROR)
      target_compile_options(${target} PRIVATE -Werror)
    endif()
  endif()
endfunction()

add_library(qwen_core STATIC
  "src/core/AppPaths.h" "src/core/AppPaths.cpp"
  "src/core/ChatTypes.h"
  "src/core/Settings.h" "src/core/Settings.cpp"
  "src/core/SseParser.h" "src/core/SseParser.cpp"
  "src/core/TextDecode.h" "src/core/TextDecode.cpp"
  "src/core/LogExtractor.h" "src/core/LogExtractor.cpp"
  "src/core/LogExcerptBuilder.cpp"
  "src/core/LogStreamExcerpt.cpp"
  "src/core/FolderLogScanner.h" "src/core/FolderLogScanner.cpp"
  "src/core/PathDetector.h" "src/core/PathDetector.cpp"
  "src/core/PathMapper.h" "src/core/PathMapper.cpp"
  "src/core/MakeText.h" "src/core/MakeText.cpp"
  "src/core/CommandPlanner.h" "src/core/CommandPlanner.cpp"
  "src/core/ChatStoreUtil.h"
  "src/core/ChatStore.h" "src/core/ChatStore.cpp" "src/core/ChatStoreList.cpp"
  "src/core/UrlBuilder.h" "src/core/UrlBuilder.cpp"
  "src/core/PromptBuilder.h" "src/core/PromptBuilder.cpp"
  "src/core/MarkdownBlocks.h" "src/core/MarkdownBlocks.cpp"
  "src/core/InlineMarkdown.h" "src/core/InlineMarkdown.cpp"
  "src/core/CodeHighlight.h" "src/core/CodeHighlight.cpp"
  "src/core/NotifyPolicy.h" "src/core/NotifyPolicy.cpp"
  "src/core/ContextBuilder.h" "src/core/ContextBuilder.cpp"
  "src/net/ChatClient.h" "src/net/ChatClient.cpp"
  "src/net/ChatClientAux.cpp" "src/net/ChatClientAuxResult.cpp"
  "src/net/ChatClientAuxModels.cpp" "src/net/ChatClientStream.cpp"
  "src/run/RunProcess.h" "src/run/RunProcess.cpp"
  "src/agent/AgentTypes.h"
  "src/agent/ToolUtil.h"
  "src/agent/AgentGuard.h" "src/agent/AgentGuardPath.cpp"
  "src/agent/AgentGuardCmd.cpp" "src/agent/AgentGuardScan.cpp"
  "src/agent/AgentGuardCmd2.cpp" "src/agent/AgentGuardInline.cpp"
  "src/agent/AgentGuardArgv.cpp" "src/agent/AgentGuardWrap.cpp"
  "src/agent/AgentProcUtil.h" "src/agent/AgentProcUtil.cpp"
  "src/agent/AgentProtocol.h" "src/agent/AgentProtocol.cpp"
  "src/agent/AgentCompress.cpp"
  "src/agent/AgentTools.h" "src/agent/AgentTools.cpp"
  "src/agent/AgentToolsRead.cpp" "src/agent/AgentToolsEdit.cpp"
  "src/agent/AgentToolsSearch.cpp" "src/agent/AgentToolsRun.cpp"
  "src/agent/AgentToolsExec.cpp" "src/agent/AgentToolsProc.cpp"
  "src/agent/AgentRun.h" "src/agent/AgentRun.cpp" "src/agent/AgentRunTool.cpp"
  "src/session/ChatSession.h" "src/session/ChatSession.cpp"
  "src/session/ChatSessionAgent.cpp"
  "src/core/WindowFrameGeom.h" "src/core/WindowFrameGeom.cpp"
  "src/core/NetDiagnostics.h" "src/core/NetDiagnostics.cpp"
  "src/core/NetHints.cpp"
  "src/core/SmartExcerpt.h" "src/core/SmartExcerpt.cpp"
  "src/core/SmartExcerptLabel.cpp"
  "src/core/ImagePayload.h" "src/core/ImagePayload.cpp"
)
target_include_directories(qwen_core PUBLIC src)
target_link_libraries(qwen_core PUBLIC Qt6::Core Qt6::Network Qt6::Concurrent)
qwen_warnings(qwen_core)

add_library(qwen_ui STATIC
  "src/ui/Theme.h" "src/ui/Theme.cpp" "src/ui/ThemeExtra.cpp"
  "src/ui/ImagePayloadUi.h" "src/ui/ImagePayloadUi.cpp"
  "src/ui/AppIcon.h" "src/ui/AppIcon.cpp"
  "src/ui/ToggleSwitch.h" "src/ui/ToggleSwitch.cpp"
  "src/ui/TitleBar.h" "src/ui/TitleBar.cpp"
  "src/ui/WindowFrameNative.h" "src/ui/WindowFrameNative.cpp"
  "src/ui/WindowFrameWin32.cpp" "src/ui/WindowFrameHit.cpp"
  "src/ui/WindowFrameMax.cpp"
  "src/ui/WindowFrameWinUtil.h"
  "src/ui/WorkDirLabel.h" "src/ui/WorkDirLabel.cpp"
  "src/ui/TypingIndicator.h" "src/ui/TypingIndicator.cpp"
  "src/ui/CodeBlock.h" "src/ui/CodeBlock.cpp"
  "src/ui/AssistantBubble.h" "src/ui/AssistantBubble.cpp"
  "src/ui/UserBubble.h" "src/ui/UserBubble.cpp"
  "src/ui/LogCard.h" "src/ui/LogCard.cpp"
  "src/ui/ConfirmCard.h" "src/ui/ConfirmCard.cpp"
  "src/ui/RunCard.h" "src/ui/RunCard.cpp"
  "src/ui/ToolCard.h" "src/ui/ToolCard.cpp" "src/ui/ToolCardState.cpp"
  "src/ui/ChatView.h" "src/ui/ChatView.cpp" "src/ui/ChatViewCards.cpp"
  "src/ui/ChatViewZoom.cpp" "src/ui/ChatViewTool.cpp"
  "src/ui/InputEdit.h"
  "src/ui/InputBar.h" "src/ui/InputBar.cpp" "src/ui/InputBarPaste.cpp"
  "src/ui/SettingsDrawer.h" "src/ui/SettingsDrawer.cpp"
  "src/ui/SettingsDrawerLoad.cpp" "src/ui/SettingsDrawerModel.cpp"
  "src/ui/SettingsDrawerPrompt.cpp" "src/ui/SettingsDrawerExtra.cpp"
  "src/ui/SettingsDrawerAgent.cpp"
  "src/ui/MainWindow.h"
  "src/ui/MainWindow.cpp"
  "src/ui/MainWindowEvents.cpp"
  "src/ui/MainWindowBuild.cpp"
  "src/ui/MainWindowSend.cpp"
  "src/ui/MainWindowAttach.cpp"
  "src/ui/MainWindowAttachFile.cpp"
  "src/ui/MainWindowRun.cpp"
  "src/ui/MainWindowSession.cpp"
  "src/ui/MainWindowSettings.cpp"
  "src/ui/MainWindowHistory.cpp"
  "src/ui/MainWindowTools.cpp"
  resources/resources.qrc
)
target_include_directories(qwen_ui PUBLIC src)
target_link_libraries(qwen_ui PUBLIC qwen_core Qt6::Widgets Qt6::Gui Qt6::Concurrent)
if(WIN32)
  target_link_libraries(qwen_ui PRIVATE dwmapi user32)
endif()
qwen_warnings(qwen_ui)

qt_add_executable(qwen-launcher
  src/app/main.cpp
)
target_link_libraries(qwen-launcher PRIVATE qwen_ui qwen_core)
qwen_warnings(qwen-launcher)
if(WIN32)
  set_target_properties(qwen-launcher PROPERTIES WIN32_EXECUTABLE TRUE)
  # Absolute icon path via configure_file avoids rc.exe RC2135 when the
  # build dir is not the source dir.
  set(QWEN_LAUNCHER_ICON
      "${CMAKE_CURRENT_SOURCE_DIR}/resources/qwen_launcher.ico")
  configure_file(resources/qwen_launcher.rc.in
                 "${CMAKE_CURRENT_BINARY_DIR}/qwen_launcher.rc" @ONLY)
  target_sources(qwen-launcher PRIVATE
                 "${CMAKE_CURRENT_BINARY_DIR}/qwen_launcher.rc")
endif()
if(UNIX AND NOT APPLE)
  set_target_properties(qwen-launcher PROPERTIES
    BUILD_RPATH "\$ORIGIN/lib" INSTALL_RPATH "\$ORIGIN/lib")
  target_link_options(qwen-launcher PRIVATE "-Wl,--disable-new-dtags")
endif()

enable_testing()
add_subdirectory(tests)
