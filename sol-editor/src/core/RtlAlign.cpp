#include "RtlAlign.h"

#include <QStringList>
#include <QVector>

#include "RtlAlignParse.h"

void alignRtlGroups(QVector<RtlLine>& lines);
void alignRtlComments(QVector<RtlLine>& lines);

QString alignRtlText(const QString& text)
{
    const QStringList raw = expandRtlTabs(text).split(QLatin1Char('\n'));
    QVector<RtlLine> lines;
    lines.reserve(raw.size());
    bool inBlock = false;
    for (const QString& l : raw) {
        lines.append(parseRtlLine(l, &inBlock));
    }
    alignRtlGroups(lines);
    alignRtlComments(lines);
    QStringList out;
    out.reserve(raw.size());
    for (const RtlLine& l : lines) {
        out.append(finalRtlLine(l));
    }
    return out.join(QLatin1Char('\n'));
}
