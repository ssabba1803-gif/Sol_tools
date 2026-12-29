#include "Shortcuts.h"

#include <algorithm>

namespace {
const QVector<ActionInfo>& infos()
{
    static const QVector<ActionInfo> list = {
        { Action::Save, "save", "저장", "Ctrl+S" },
        { Action::Find, "find", "찾기", "Ctrl+F" },
        { Action::Replace, "replace", "바꾸기", "Ctrl+H" },
        { Action::Goto, "goto", "줄 이동", "Ctrl+G" },
        { Action::RtlAlign, "rtl_align", "RTL 자동 줄맞춤", "Alt+A" },
        { Action::CloseTab, "close_tab", "탭 닫기", "Ctrl+W" },
        { Action::NextTab, "next_tab", "다음 탭", "Ctrl+Tab" },
        { Action::OpenFile, "open_file", "파일 열기", "Ctrl+O" },
        { Action::OpenFolder, "open_folder", "폴더 열기", "Ctrl+Shift+O" },
        { Action::ToggleTree, "toggle_tree", "탐색기 트리 토글", "Ctrl+B" },
        { Action::FindInFiles, "find_in_files", "폴더 전체 찾기",
          "Ctrl+Shift+F" },
        { Action::ReplaceInFiles, "replace_in_files", "폴더 전체 바꾸기",
          "Ctrl+Shift+H" },
        { Action::ShowKeys, "show_keys", "단축키 보기", "F1" },
        { Action::Definition, "definition", "정의로 이동", "F12" },
        { Action::QuickOpen, "quick_open", "빠른 파일 열기", "Ctrl+P" },
        { Action::Compare, "compare", "좌우 비교", "Ctrl+Shift+D" },
        { Action::NavBack, "nav_back", "이전 위치로", "Alt+Left" },
        { Action::NavForward, "nav_forward", "다음 위치로", "Alt+Right" },
        { Action::AddCursorUp, "cursor_up_add", "위 줄에 커서 추가",
          "Ctrl+Alt+Up" },
        { Action::AddCursorDown, "cursor_down_add", "아래 줄에 커서 추가",
          "Ctrl+Alt+Down" },
        { Action::MoveLineUp, "move_line_up", "현재 줄 위로 이동",
          "Alt+Up" },
        { Action::MoveLineDown, "move_line_down", "현재 줄 아래로 이동",
          "Alt+Down" },
        { Action::ToggleComment, "toggle_comment", "줄 주석 토글",
          "Ctrl+/" },
        { Action::SelectNextOccurrence, "select_next_occurrence",
          "다음 같은 단어 선택", "Ctrl+D" },
        { Action::DuplicateLineUp, "duplicate_line_up", "현재 줄 위로 복제",
          "Shift+Alt+Up" },
        { Action::DuplicateLineDown, "duplicate_line_down",
          "현재 줄 아래로 복제", "Shift+Alt+Down" },
        { Action::DeleteLine, "delete_line", "현재 줄 삭제",
          "Ctrl+Shift+K" },
    };
    return list;
}

const ActionInfo* infoFor(Action action)
{
    const auto& list = infos();
    const auto it = std::find_if(list.cbegin(), list.cend(),
        [action](const ActionInfo& i) { return i.action == action; });
    return it == list.cend() ? nullptr : &(*it);
}
}  // namespace

const QVector<ActionInfo>& shortcutActions()
{
    return infos();
}

QString actionLabel(Action action)
{
    const ActionInfo* info = infoFor(action);
    return info ? QString::fromUtf8(info->label) : QString();
}

QString actionId(Action action)
{
    const ActionInfo* info = infoFor(action);
    return info ? QString::fromLatin1(info->id) : QString();
}
