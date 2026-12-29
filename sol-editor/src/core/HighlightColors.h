#pragma once

#include <QColor>
#include <QString>
#include <QVector>

enum class BoxColor { Yellow, Sky, Green, Pink, Purple, Orange };

struct BoxColorInfo {
    BoxColor color;
    const char* name;
    const char* hex;
};

const QVector<BoxColorInfo>& boxColors();
QColor boxColorValue(BoxColor color);
QString boxColorName(BoxColor color);
