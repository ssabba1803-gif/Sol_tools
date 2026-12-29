#include "SearchUtil.h"

QVector<MatchPos> runSearch(const QString& text, const QString& needle,
                            bool caseSensitive, const CancelFlag& cancel,
                            bool* truncated)
{
    QVector<MatchPos> out;
    if (truncated) {
        *truncated = false;
    }
    if (needle.isEmpty()) {
        return out;
    }
    const Qt::CaseSensitivity cs =
        caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive;
    const int step = needle.size();
    const int lastStart = text.size() - step;
    int from = 0;
    while (from <= lastStart) {
        const bool checkCancel = (out.size() & 0x3FF) == 0;
        if (checkCancel && cancel && cancel->load()) {
            break;
        }
        const int idx = text.indexOf(needle, from, cs);
        if (idx < 0) {
            break;
        }
        const bool full = out.size() >= kMaxSearchMatches;
        if (full && truncated) {
            *truncated = true;
        }
        if (full) {
            break;
        }
        out.append({ idx, step });
        from = idx + step;
    }
    return out;
}
