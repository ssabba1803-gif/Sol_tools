#pragma once

#include <QString>

namespace theme {

inline const QString kBg = QStringLiteral("#141418");
inline const QString kPanel = QStringLiteral("#18181B");
inline const QString kAccent = QStringLiteral("#8B5CF6");
inline const QString kAccentLight = QStringLiteral("#A78BFA");
inline const QString kText = QStringLiteral("#E4E4EE");
inline const QString kMuted = QStringLiteral("#8A8A9A");

QString appStyle();
QString baseStyle();
QString mailStyle();
QString drawerStyle();

}  // namespace theme
