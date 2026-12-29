#include "DiffEngine.h"

#include "DiffInternal.h"

namespace {
DiffRow fixedRow(const QStringList& left, const QStringList& right,
                 int i, bool ignoreWs)
{
    DiffRow row;
    row.left = i;
    row.right = i;
    const bool same =
        DiffInternal::lineEqual(left.at(i), right.at(i), ignoreWs);
    row.kind = same ? DiffKind::Equal : DiffKind::Modified;
    const bool changed = !same;
    if (changed) {
        DiffInternal::wordSpans(left.at(i), right.at(i), ignoreWs,
                                &row.leftSpans, &row.rightSpans);
    }
    return row;
}

void computeBlocks(DiffResult* out)
{
    bool inBlock = false;
    for (int i = 0; i < out->rows.size(); ++i) {
        const bool diff = out->rows.at(i).kind != DiffKind::Equal;
        if (diff && !inBlock) {
            out->blocks.append(i);
        }
        inBlock = diff;
    }
}

void buildFixed(const QStringList& left, const QStringList& right,
                bool ignoreWs, DiffResult* out)
{
    const int n = qMax(left.size(), right.size());
    for (int i = 0; i < n; ++i) {
        const bool hasL = i < left.size();
        const bool hasR = i < right.size();
        if (hasL && hasR) {
            out->rows.append(fixedRow(left, right, i, ignoreWs));
            continue;
        }
        if (hasL) {
            DiffRow row;
            row.left = i;
            row.kind = DiffKind::Removed;
            out->rows.append(row);
            continue;
        }
        DiffRow row;
        row.right = i;
        row.kind = DiffKind::Added;
        out->rows.append(row);
    }
}

void buildSmart(const QStringList& left, const QStringList& right,
                bool ignoreWs, DiffResult* out)
{
    QStringList ka;
    QStringList kb;
    ka.reserve(left.size());
    kb.reserve(right.size());
    for (const QString& s : left) {
        ka.append(DiffInternal::lineKey(s, ignoreWs));
    }
    for (const QString& s : right) {
        kb.append(DiffInternal::lineKey(s, ignoreWs));
    }
    const QVector<QPair<int, int>> matches =
        DiffInternal::myersMatches(ka, kb);
    int ai = 0;
    int bi = 0;
    for (const QPair<int, int>& p : matches) {
        if (p.first > ai || p.second > bi) {
            DiffInternal::alignBlock(left, ai, p.first, right, bi, p.second,
                                     ignoreWs, &out->rows);
        }
        DiffRow eq;
        eq.left = p.first;
        eq.right = p.second;
        eq.kind = DiffKind::Equal;
        out->rows.append(eq);
        ai = p.first + 1;
        bi = p.second + 1;
    }
    if (ai < left.size() || bi < right.size()) {
        DiffInternal::alignBlock(left, ai, left.size(), right, bi,
                                 right.size(), ignoreWs, &out->rows);
    }
}
}  // namespace

QStringList diffSplitLines(const QString& text)
{
    QString t = text;
    t.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    t.replace(QLatin1Char('\r'), QLatin1Char('\n'));
    QStringList lines = t.split(QLatin1Char('\n'));
    if (!lines.isEmpty() && lines.last().isEmpty()) {
        lines.removeLast();
    }
    return lines;
}

DiffResult computeDiff(const QString& leftText, const QString& rightText,
                       DiffMode mode, bool ignoreWs)
{
    const QStringList left = diffSplitLines(leftText);
    const QStringList right = diffSplitLines(rightText);
    DiffResult out;
    if (mode == DiffMode::LineFixed) {
        buildFixed(left, right, ignoreWs, &out);
    } else {
        buildSmart(left, right, ignoreWs, &out);
    }
    computeBlocks(&out);
    return out;
}
