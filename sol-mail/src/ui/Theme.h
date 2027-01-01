#pragma once

#include <QString>

namespace theme {

// v1.5 charcoal palette: soft graphite surfaces instead of near-black, with
// the purple accent kept only for selection, active and AI points.
inline const QString kBg = QStringLiteral("#26262B");
inline const QString kPanel = QStringLiteral("#2B2B30");
inline const QString kSurface = QStringLiteral("#2E2E34");
inline const QString kHover = QStringLiteral("#32323A");
inline const QString kSelected = QStringLiteral("#3A3A44");
inline const QString kBorder = QStringLiteral("#3C3C46");
inline const QString kInput = QStringLiteral("#1F1F24");
inline const QString kAccent = QStringLiteral("#8B5CF6");
inline const QString kAccentDark = QStringLiteral("#3A2C6E");
inline const QString kAccentLight = QStringLiteral("#A78BFA");
inline const QString kText = QStringLiteral("#ECECF2");
inline const QString kMuted = QStringLiteral("#B8B8C6");

QString appStyle();
QString baseStyle();
QString mailStyle();
QString drawerStyle();

}  // namespace theme
