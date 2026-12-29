#include "HighlightColors.h"

const QVector<BoxColorInfo>& boxColors()
{
    static const QVector<BoxColorInfo> colors = {
        { BoxColor::Yellow, "노랑", "#F2D248" },
        { BoxColor::Sky, "하늘", "#5CC8F5" },
        { BoxColor::Green, "연두", "#7DD87D" },
        { BoxColor::Pink, "분홍", "#F57CB5" },
        { BoxColor::Purple, "보라", "#A78BFA" },
        { BoxColor::Orange, "주황", "#F39C4A" },
    };
    return colors;
}

QColor boxColorValue(BoxColor color)
{
    for (const BoxColorInfo& info : boxColors()) {
        if (info.color == color) {
            return QColor(QString::fromLatin1(info.hex));
        }
    }
    return QColor(QStringLiteral("#F2D248"));
}

QString boxColorName(BoxColor color)
{
    for (const BoxColorInfo& info : boxColors()) {
        if (info.color == color) {
            return QString::fromUtf8(info.name);
        }
    }
    return QString();
}
