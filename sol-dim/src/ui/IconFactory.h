#pragma once

#include <QColor>
#include <QIcon>
#include <QPixmap>

namespace iconfactory {

// Pickle Purple round badge with a crescent moon, drawn in code (no assets).
QPixmap logoPixmap(int size);
QPixmap swatchPixmap(const QColor& color, int size = 12);
QIcon appIcon();

}  // namespace iconfactory
