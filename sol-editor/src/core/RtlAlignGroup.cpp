#include "RtlAlignParse.h"

#include "RtlAlignInternal.h"

void alignInstance(QVector<RtlLine>& lines, int from, int to);

namespace {
QString padded(const QString& s, int width)
{
    if (s.size() >= width) {
        return s;
    }
    return s + QString(width - s.size(), QLatin1Char(' '));
}

QString fieldAt(const RtlLine& l, int idx)
{
    return idx < l.fields.size() ? l.fields.at(idx) : QString();
}

int maxLen(const QVector<RtlLine>& lines, int from, int to, int field)
{
    int m = 0;
    for (int i = from; i < to; ++i) {
        m = qMax(m, fieldAt(lines.at(i), field).size());
    }
    return m;
}

int maxIndent(const QVector<RtlLine>& lines, int from, int to)
{
    int m = 0;
    for (int i = from; i < to; ++i) {
        m = qMax(m, int(lines.at(i).indent.size()));
    }
    return m;
}

QString prefixFor(const RtlLine& l, int indentW)
{
    QString out = l.indent;
    if (out.size() < indentW) {
        out += QString(indentW - out.size(), QLatin1Char(' '));
    }
    return out;
}

void alignPort(QVector<RtlLine>& lines, int from, int to)
{
    const int kwW = maxLen(lines, from, to, 0);
    const int typeW = maxLen(lines, from, to, 1);
    const int rangeW = maxLen(lines, from, to, 2);
    for (int i = from; i < to; ++i) {
        RtlLine& l = lines[i];
        QString out = rtlFixedIndent() + padded(fieldAt(l, 0), kwW);
        if (typeW > 0) {
            out += QStringLiteral(" ") + padded(fieldAt(l, 1), typeW);
        }
        if (rangeW > 0) {
            out += QStringLiteral(" ") + padded(fieldAt(l, 2), rangeW);
        }
        out += QStringLiteral(" ") + fieldAt(l, 3);
        l.code = out;
        l.structured = true;
    }
}

void alignDecl(QVector<RtlLine>& lines, int from, int to)
{
    const int indW = maxIndent(lines, from, to);
    const int kwW = maxLen(lines, from, to, 0);
    const int rangeW = maxLen(lines, from, to, 1);
    for (int i = from; i < to; ++i) {
        RtlLine& l = lines[i];
        QString out = prefixFor(l, indW) + padded(fieldAt(l, 0), kwW);
        if (rangeW > 0) {
            out += QStringLiteral(" ") + padded(fieldAt(l, 1), rangeW);
        }
        out += QStringLiteral(" ") + fieldAt(l, 2);
        l.code = out;
        l.structured = true;
    }
}

void alignConnect(QVector<RtlLine>& lines, int from, int to)
{
    const int indW = maxIndent(lines, from, to);
    const int portW = maxLen(lines, from, to, 0);
    for (int i = from; i < to; ++i) {
        RtlLine& l = lines[i];
        l.code = prefixFor(l, indW) + padded(fieldAt(l, 0), portW)
            + QStringLiteral(" ") + fieldAt(l, 1);
        l.structured = true;
    }
}

void alignAssign(QVector<RtlLine>& lines, int from, int to)
{
    const int indW = maxIndent(lines, from, to);
    const int lhsW = maxLen(lines, from, to, 0);
    for (int i = from; i < to; ++i) {
        RtlLine& l = lines[i];
        l.code = prefixFor(l, indW) + QStringLiteral("assign ")
            + padded(fieldAt(l, 0), lhsW) + QStringLiteral(" = ")
            + fieldAt(l, 1);
        l.structured = true;
    }
}

void alignRun(QVector<RtlLine>& lines, int from, int to)
{
    switch (lines.at(from).kind) {
    case RtlKind::Port: alignPort(lines, from, to); break;
    case RtlKind::Decl: alignDecl(lines, from, to); break;
    case RtlKind::Connect: alignConnect(lines, from, to); break;
    case RtlKind::Assign: alignAssign(lines, from, to); break;
    case RtlKind::Instance: alignInstance(lines, from, to); break;
    case RtlKind::Other: break;
    }
}
}  // namespace

void alignRtlGroups(QVector<RtlLine>& lines)
{
    int i = 0;
    const int n = lines.size();
    while (i < n) {
        if (!lines.at(i).safe || lines.at(i).kind == RtlKind::Other) {
            ++i;
            continue;
        }
        int j = i + 1;
        while (j < n && lines.at(j).safe
               && lines.at(j).kind == lines.at(i).kind) {
            ++j;
        }
        if (j - i >= 2) {
            alignRun(lines, i, j);
        } else if (lines.at(i).kind == RtlKind::Port
                   || lines.at(i).kind == RtlKind::Instance) {
            alignRun(lines, i, j);
        }
        i = j;
    }
}
