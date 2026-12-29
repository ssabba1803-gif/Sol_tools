#include <algorithm>

#include "QuickOpenIndex.h"

namespace {
bool isBoundaryChar(QChar c)
{
    return c == QLatin1Char('/') || c == QLatin1Char('_')
        || c == QLatin1Char('-') || c == QLatin1Char('.');
}

int gapBonus(int kind)
{
    return kind >= 0 ? (kind == 0 ? 12 : (kind == 1 ? 14 : 6)) : 0;
}

bool fuzzyScore(const QuickFile& file, const QString& query, int* scoreOut,
                QVector<int>* positions)
{
    const QString& rel = file.rel;
    const QString rl = rel.toLower();
    const QString ql = query.toLower();
    const int base = int(rel.lastIndexOf(QLatin1Char('/'))) + 1;
    int qi = 0;
    int score = 0;
    int lastPos = -1;
    QVector<int> pos;
    for (int i = 0; i < rl.size() && qi < ql.size(); ++i) {
        if (rl.at(i) != ql.at(qi)) {
            continue;
        }
        pos.append(i);
        int add = 10;
        const bool contiguous = i == lastPos + 1;
        add += gapBonus(contiguous ? 0 : -1);
        const bool boundary = i == 0 || i == base
            || isBoundaryChar(rel.at(i - 1));
        add += gapBonus(boundary ? 1 : -1);
        const bool inBase = i >= base;
        add += gapBonus(inBase ? 2 : -1);
        const bool baseStart = i == base && qi == 0;
        add += baseStart ? 16 : 0;
        score += add;
        lastPos = i;
        ++qi;
    }
    if (qi < ql.size()) {
        return false;
    }
    const bool subRel = rl.contains(ql);
    const bool subBase = rl.mid(base).contains(ql);
    score += subRel ? 80 : 0;
    score += subBase ? 120 : 0;
    score -= rel.size() - pos.size();
    if (file.binary) {
        score -= 200;
    }
    *scoreOut = score;
    *positions = pos;
    return true;
}

QVector<QuickMatch> emptyQueryMatches(const QVector<QuickFile>& files,
                                      int limit)
{
    QVector<QuickMatch> out;
    const int passes = 2;
    for (int pass = 0; pass < passes; ++pass) {
        const bool wantBinary = pass == 1;
        for (int i = 0; i < files.size() && out.size() < limit; ++i) {
            if (files.at(i).binary != wantBinary) {
                continue;
            }
            QuickMatch m;
            m.fileIndex = i;
            out.append(m);
        }
    }
    return out;
}
}  // namespace

QVector<QuickMatch> quickFilter(const QVector<QuickFile>& files,
                                const QString& query, int limit)
{
    if (limit <= 0) {
        return {};
    }
    QVector<QuickMatch> out;
    const QString q = query.trimmed();
    if (q.isEmpty()) {
        return emptyQueryMatches(files, limit);
    }
    for (int i = 0; i < files.size(); ++i) {
        int score = 0;
        QVector<int> pos;
        const bool hit = fuzzyScore(files.at(i), q, &score, &pos);
        if (!hit) {
            continue;
        }
        QuickMatch m;
        m.fileIndex = i;
        m.score = score;
        m.positions = pos;
        out.append(m);
    }
    std::sort(out.begin(), out.end(), [&files](const QuickMatch& a,
                                               const QuickMatch& b) {
        if (a.score != b.score) {
            return a.score > b.score;
        }
        return files.at(a.fileIndex).rel < files.at(b.fileIndex).rel;
    });
    if (out.size() > limit) {
        out.resize(limit);
    }
    return out;
}
