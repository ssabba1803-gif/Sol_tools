#include "RtlAlignParse.h"

namespace {
void padRun(QVector<RtlLine>& lines, int from, int to, int maxCode)
{
    for (int k = from; k < to; ++k) {
        RtlLine& l = lines[k];
        const int target = maxCode + 2;
        if (l.code.size() < target) {
            l.code += QString(target - l.code.size(), QLatin1Char(' '));
        }
        l.commentPadded = true;
    }
}
}  // namespace

void alignRtlComments(QVector<RtlLine>& lines)
{
    int i = 0;
    const int n = lines.size();
    while (i < n) {
        if (!lines.at(i).commentSafe || lines.at(i).comment.isEmpty()) {
            ++i;
            continue;
        }
        int j = i;
        int maxCode = 0;
        while (j < n && lines.at(j).commentSafe
               && !lines.at(j).comment.isEmpty()) {
            maxCode = qMax(maxCode, int(lines.at(j).code.size()));
            ++j;
        }
        if (j - i >= 2) {
            padRun(lines, i, j, maxCode);
        }
        i = qMax(j, i + 1);
    }
}
