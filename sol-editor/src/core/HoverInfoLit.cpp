#include <QRegularExpression>

#include "HoverInfoHelp.h"
#include "ParamEval.h"

QString HoverHelp::lineOf(const QString& text, int lineNo)
{
    if (lineNo < 0) {
        return QString();
    }
    int pos = 0;
    for (int i = 0; i < lineNo; ++i) {
        pos = int(text.indexOf(QLatin1Char('\n'), pos));
        if (pos < 0) {
            return QString();
        }
        ++pos;
    }
    int end = int(text.indexOf(QLatin1Char('\n'), pos));
    if (end < 0) {
        end = text.size();
    }
    QString l = text.mid(pos, end - pos);
    if (l.endsWith(QLatin1Char('\r'))) {
        l.chop(1);
    }
    return l;
}

bool HoverHelp::rangeTip(const QString& lineText, int col, HoverTip* tip)
{
    static const QRegularExpression re(
        QStringLiteral("\\[(\\d+)\\s*:\\s*(\\d+)\\]"));
    auto it = re.globalMatch(lineText);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        const int s = int(m.capturedStart());
        const int e = int(m.capturedEnd());
        const bool inside = col >= s && col <= e;
        if (!inside) {
            continue;
        }
        const int msb = m.captured(1).toInt();
        const int lsb = m.captured(2).toInt();
        const int width = qAbs(msb - lsb) + 1;
        tip->valid = true;
        tip->title = m.captured(0);
        tip->lines.clear();
        tip->lines << QStringLiteral("%1 bits").arg(width);
        return true;
    }
    return false;
}

bool HoverHelp::literalTip(const QString& lineText, int col, HoverTip* tip)
{
    static const QRegularExpression re(QStringLiteral(
        "\\d*'[sS]?[bBoOdDhH][0-9a-fA-F_xXzZ?]+"
        "|0[xX][0-9a-fA-F_]+|0[bB][01_]+|\\b\\d[\\d_]*\\b"));
    auto it = re.globalMatch(lineText);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        const int s = int(m.capturedStart());
        const int e = int(m.capturedEnd());
        const bool inside = col >= s && col <= e;
        if (!inside) {
            continue;
        }
        const QString tok = m.captured(0);
        qint64 value = 0;
        int bits = 0;
        const bool ok = ParamEval::parseNumber(tok, &value, &bits);
        if (!ok) {
            return false;
        }
        const quint64 uval = quint64(value);
        tip->valid = true;
        tip->title = tok;
        tip->lines.clear();
        tip->lines << QStringLiteral("DEC  %1").arg(value);
        tip->lines << QStringLiteral("HEX  0x%1")
                          .arg(QString::number(uval, 16).toUpper());
        tip->lines << QStringLiteral("BIN  %1")
                          .arg(ParamEval::groupedBinary(uval, bits));
        return true;
    }
    return false;
}
