#pragma once

#include <QColor>
#include <QFont>
#include <QIcon>
#include <QString>

class QApplication;

enum class DocKind;

namespace Theme {
inline constexpr const char* kAccent = "#8B5CF6";
inline constexpr const char* kAccentLight = "#A78BFA";
inline constexpr const char* kAccentHover = "#7C4DEF";
inline constexpr const char* kBg = "#18181B";
inline constexpr const char* kPanel = "#202027";
inline constexpr const char* kPanelAlt = "#18181B";
inline constexpr const char* kBorder = "#2E2E36";
inline constexpr const char* kText = "#D4D4D4";
inline constexpr const char* kTextDim = "#8A8A93";
inline constexpr const char* kZebra = "#1A1A1E";
inline constexpr const char* kCurrentLine = "#22222B";
inline constexpr const char* kSelection = "#264F78";
inline constexpr const char* kLineNumber = "#4B4D59";
inline constexpr const char* kComment = "#636775";

QColor color(const char* hex);
void apply(QApplication& app);
QString styleSheet();
QIcon appIcon();
QIcon fileIcon(bool isDir, DocKind kind);
QFont fixedFont();
}  // namespace Theme
