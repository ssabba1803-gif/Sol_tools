cmake_minimum_required(VERSION 3.21)
project(rtl_editor VERSION 1.2.0 LANGUAGES CXX)
if(WIN32)
  enable_language(RC)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(RTL_EDITOR_WERROR "Treat compiler warnings as errors" OFF)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Concurrent Test)

function(rtl_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
    if(RTL_EDITOR_WERROR)
      target_compile_options(${target} PRIVATE /WX)
    endif()
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra)
    if(RTL_EDITOR_WERROR)
      target_compile_options(${target} PRIVATE -Werror)
    endif()
  endif()
endfunction()

add_library(rtl_core STATIC
  "resources/sol_editor.qrc"
  "src/core/CancelFlag.h"
  "src/core/DiffEngine.h" "src/core/DiffEngine.cpp"
  "src/core/DiffInternal.h"
  "src/core/DiffAlign.cpp" "src/core/DiffDp.cpp" "src/core/DiffMyers.cpp"
  "src/core/DiffWords.cpp" "src/core/DiffWordSpans.cpp"
  "src/core/FileKinds.h" "src/core/FileKinds.cpp"
  "src/core/FileLoadService.h" "src/core/FileLoadService.cpp"
  "src/core/FolderScan.h" "src/core/FolderScan.cpp"
  "src/core/FolderSearch.h" "src/core/FolderSearch.cpp"
  "src/core/FolderSearchInternal.h"
  "src/core/FolderSearchRun.cpp"
  "src/core/FolderSearchService.cpp"
  "src/core/HighlightColors.h" "src/core/HighlightColors.cpp"
  "src/core/HoverInfo.h" "src/core/HoverInfo.cpp"
  "src/core/HoverInfoHelp.h" "src/core/HoverInfoLit.cpp"
  "src/core/HoverInfoPort.cpp"
  "src/core/HoverInfoVar.cpp"
  "src/core/NavHistory.h" "src/core/NavHistory.cpp"
  "src/core/ParamEval.h" "src/core/ParamEval.cpp"
  "src/core/ParamEvalInternal.h" "src/core/ParamEvalFormat.cpp"
  "src/core/ParamEvalLex.cpp" "src/core/ParamEvalOps.cpp"
  "src/core/ParamEvalOverflow.cpp"
  "src/core/ParamEvalParse.cpp" "src/core/ParamEvalPrimary.cpp"
  "src/core/ProjectIndex.h" "src/core/ProjectIndex.cpp"
  "src/core/ProjectIndexService.h" "src/core/ProjectIndexService.cpp"
  "src/core/QuickOpenIndex.h" "src/core/QuickOpenIndex.cpp"
  "src/core/QuickOpenMatch.cpp"
  "src/core/QuickOpenService.h" "src/core/QuickOpenService.cpp"
  "src/core/RtlAlign.h" "src/core/RtlAlign.cpp"
  "src/core/RtlAlignInternal.h"
  "src/core/RtlAlignParse.h" "src/core/RtlAlignParse.cpp"
  "src/core/RtlAlignFields.cpp" "src/core/RtlAlignFields2.cpp"
  "src/core/RtlAlignGroup.cpp" "src/core/RtlAlignComment.cpp"
  "src/core/RtlAlignInstance.cpp" "src/core/RtlAlignTabs.cpp"
  "src/core/SearchService.h" "src/core/SearchService.cpp"
  "src/core/SearchTypes.h"
  "src/core/SearchUtil.h" "src/core/SearchUtil.cpp"
  "src/core/SessionStore.h" "src/core/SessionStore.cpp"
  "src/core/Settings.h" "src/core/Settings.cpp"
  "src/core/Shortcuts.h" "src/core/Shortcuts.cpp"
  "src/core/ShortcutTable.cpp"
  "src/core/TextIo.h" "src/core/TextIo.cpp" "src/core/TextIoCodec.cpp"
  "src/core/TextIoEncode.cpp" "src/core/TextIoWrite.cpp"
  "src/core/Theme.h" "src/core/Theme.cpp" "src/core/ThemeStyle.cpp"
  "src/core/TokenIndex.h" "src/core/TokenIndex.cpp"
  "src/core/TokenIndexService.h" "src/core/TokenIndexService.cpp"
  "src/core/ToolboxLink.h" "src/core/ToolboxLink.cpp"
  "src/core/VerilogDecl.h" "src/core/VerilogDecl.cpp"
  "src/core/VerilogDeclInternal.h"
  "src/core/VerilogDeclParse.h" "src/core/VerilogDeclParse.cpp"
  "src/core/VerilogDeclNames.h" "src/core/VerilogDeclNames.cpp"
  "src/core/VerilogDeclParamParse.h" "src/core/VerilogDeclParams.cpp"
  "src/core/VerilogDeclPortParse.h" "src/core/VerilogDeclPortParse.cpp"
  "src/core/VerilogDeclScan.cpp"
  "src/core/WindowFrameGeom.h" "src/core/WindowFrameGeom.cpp"
  "src/core/ContextMenuReg.h" "src/core/ContextMenuReg.cpp"
  "src/core/ShellReveal.h" "src/core/ShellReveal.cpp"
  "src/core/WhitespaceSelect.h" "src/core/WhitespaceSelect.cpp"
)
target_include_directories(rtl_core PUBLIC src)
target_link_libraries(rtl_core PUBLIC Qt6::Core Qt6::Gui Qt6::Widgets
  Qt6::Concurrent)
rtl_warnings(rtl_core)

add_library(rtl_highlight STATIC
  "src/highlight/HighlighterFactory.h" "src/highlight/HighlighterFactory.cpp"
  "src/highlight/MakefileHighlighter.h"
  "src/highlight/MakefileHighlighter.cpp"
  "src/highlight/MarkdownHighlighter.h"
  "src/highlight/MarkdownHighlighter.cpp"
  "src/highlight/VerilogHighlighter.h"
  "src/highlight/VerilogHighlighterInternal.h"
  "src/highlight/VerilogHighlighter.cpp"
  "src/highlight/VerilogHighlighterScan.cpp"
  "src/highlight/VerilogHighlighterTokens.cpp"
  "src/highlight/VerilogKeywords.cpp"
  "src/highlight/VerilogNumbers.cpp"
)
target_include_directories(rtl_highlight PUBLIC src)
target_link_libraries(rtl_highlight PUBLIC Qt6::Gui rtl_core)
rtl_warnings(rtl_highlight)

add_library(rtl_editor STATIC
  "src/editor/LineNumberArea.h" "src/editor/LineNumberArea.cpp"
  "src/editor/EditorOverlay.h" "src/editor/EditorExtras.h"
  "src/editor/EditorWidget.h"
  "src/editor/EditorWidget.cpp"
  "src/editor/EditorWidgetActions.cpp"
  "src/editor/EditorWidgetBookmarks.cpp"
  "src/editor/EditorWidgetHover.cpp"
  "src/editor/EditorWidgetOverlay.cpp"
  "src/editor/EditorWidgetDoc.cpp"
  "src/editor/EditorWidgetPaint.cpp"
  "src/editor/EditorWidgetSelections.cpp"
  "src/editor/EditorWidgetInput.cpp"
  "src/editor/EditorWidgetDoubleClick.cpp"
  "src/editor/EditorWidgetEdit.cpp"
  "src/editor/EditorWidgetState.cpp"
  "src/editor/EditorWidgetBoxes.cpp"
  "src/editor/EditorWidgetAlign.cpp"
  "src/editor/EditorWidgetMulti.cpp"
  "src/editor/EditorWidgetMultiInput.cpp"
  "src/editor/EditorWidgetMultiEdit.cpp"
  "src/editor/EditorWidgetMultiClip.cpp"
  "src/editor/EditorWidgetMultiVertical.cpp"
  "src/editor/EditorWidgetLineMove.cpp"
  "src/editor/EditorLineHelp.h"
  "src/editor/EditorWidgetComment.cpp"
  "src/editor/EditorWidgetOccurrence.cpp"
  "src/editor/EditorWidgetEditOps.cpp"
  "src/editor/EditorMenu.h" "src/editor/EditorMenu.cpp"
  "src/editor/ToolboxMenu.h" "src/editor/ToolboxMenu.cpp"
  "src/editor/FindBar.h" "src/editor/FindBar.cpp"
  "src/editor/FindBarApi.cpp"
  "src/editor/GotoBar.h" "src/editor/GotoBar.cpp"
  "src/editor/CodeView.h"
  "src/editor/CodeView.cpp"
  "src/editor/CodeViewSearch.cpp"
  "src/editor/CodeViewReplace.cpp"
)
target_include_directories(rtl_editor PUBLIC src)
target_link_libraries(rtl_editor PUBLIC Qt6::Widgets Qt6::Concurrent
  rtl_core rtl_highlight)
rtl_warnings(rtl_editor)

add_library(rtl_ui STATIC
  "src/ui/FileTree.h" "src/ui/FileTree.cpp"
  "src/ui/FileTreeNotice.cpp"
  "src/ui/MonoIcons.h" "src/ui/MonoIcons.cpp"
  "src/ui/TitleBar.h" "src/ui/TitleBar.cpp"
  "src/ui/TitleCapsule.h" "src/ui/TitleCapsule.cpp"
  "src/ui/WindowDragStrip.h" "src/ui/WindowDragStrip.cpp"
  "src/ui/TabBar.h" "src/ui/TabBar.cpp"
  "src/ui/WindowResizer.h" "src/ui/WindowResizer.cpp"
  "src/ui/WindowFrameNative.h" "src/ui/WindowFrameNative.cpp"
  "src/ui/WindowFrameWin32.cpp" "src/ui/WindowFrameHit.cpp"
  "src/ui/WindowFrameWinUtil.h"
  "src/ui/ShortcutsPanel.h" "src/ui/ShortcutsPanel.cpp"
  "src/ui/ShortcutsPanelApi.cpp" "src/ui/ShortcutsPanelCapture.cpp"
  "src/ui/GlobalSearchPanel.h" "src/ui/GlobalSearchPanel.cpp"
  "src/ui/GlobalSearchPanelApi.cpp" "src/ui/GlobalSearchPanelTree.cpp"
  "src/ui/MainWindow.h"
  "src/ui/MainWindow.cpp"
  "src/ui/MainWindowUi.cpp"
  "src/ui/MainWindowWelcome.cpp"
  "src/ui/MainWindowFiles.cpp"
  "src/ui/MainWindowLoad.cpp"
  "src/ui/MainWindowDialogs.cpp"
  "src/ui/MainWindowSave.cpp"
  "src/ui/MainWindowReplaceDisk.cpp" "src/ui/ReplaceHelpers.h"
  "src/ui/MainWindowTabs.cpp"
  "src/ui/MainWindowSlots.cpp"
  "src/ui/MainWindowShortcuts.cpp"
  "src/ui/MainWindowSearch.cpp"
  "src/ui/MainWindowReplace.cpp"
  "src/ui/MainWindowTree.cpp"
  "src/ui/MainWindowNav.cpp"
  "src/ui/MainWindowDiff.cpp"
  "src/ui/MainWindowQuickOpen.cpp"
  "src/ui/MainWindowSession.cpp"
  "src/ui/MainWindowInit.cpp"
  "src/ui/MainWindowMenu.cpp"
  "src/ui/SessionRestore.h"
  "src/ui/DiffView.h" "src/ui/DiffView.cpp"
  "src/ui/DiffViewRender.cpp" "src/ui/DiffViewNav.cpp"
  "src/ui/DiffViewUi.cpp" "src/ui/DiffViewLive.cpp"
  "src/ui/QuickOpenPanel.h" "src/ui/QuickOpenPanel.cpp"
  "src/ui/QuickOpenPanelApi.cpp"
)
target_include_directories(rtl_ui PUBLIC src)
target_link_libraries(rtl_ui PUBLIC rtl_editor rtl_core rtl_highlight
  Qt6::Widgets)
if(WIN32)
  target_link_libraries(rtl_ui PRIVATE dwmapi user32)
endif()
rtl_warnings(rtl_ui)

qt_add_executable(rtl-editor src/app/main.cpp)
target_link_libraries(rtl-editor PRIVATE rtl_ui)
rtl_warnings(rtl-editor)
if(WIN32)
  set_target_properties(rtl-editor PROPERTIES WIN32_EXECUTABLE TRUE)
  target_sources(rtl-editor PRIVATE "resources/app.rc")
endif()
set_target_properties(rtl-editor PROPERTIES OUTPUT_NAME "sol-editor")
if(UNIX AND NOT APPLE)
  set_target_properties(rtl-editor PROPERTIES
    BUILD_RPATH "\$ORIGIN/lib" INSTALL_RPATH "\$ORIGIN/lib")
  target_link_options(rtl-editor PRIVATE "-Wl,--disable-new-dtags")
endif()

enable_testing()
add_subdirectory(tests)
