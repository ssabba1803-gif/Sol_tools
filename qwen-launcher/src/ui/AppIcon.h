#pragma once

#include <QIcon>
#include <QPixmap>

namespace appicon {

QPixmap basePixmap(int size = 64);
QPixmap badgePixmap(int size = 64);
QIcon base();
QIcon badge();
bool usesResourceIcon();

}  // namespace appicon
