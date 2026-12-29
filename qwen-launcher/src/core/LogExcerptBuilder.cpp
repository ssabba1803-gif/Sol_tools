#include "core/LogExtractor.h"

#include <QPair>
#include <QVector>

namespace logx {

namespace {

constexpr int kContext = 3;
constexpr int kMaxLineChars = 320;

struct Range {
  int first;
  int last;
};

QString lineText(const QByteArray& data, qsizetype start, qsizetype len) {
  qsizetype n = len;
  if (n > 0 && data.at(start + n - 1) == '\r') {
    --n;
  }
  QString s = QString::fromUtf8(data.constData() + start, int(n));
  if (s.size() > kMaxLineChars) {
    s = s.left(kMaxLineChars) + QStringLiteral(" …");
  }
  return s;
}

void addRange(QVector<Range>& ranges, int first, int last) {
  if (!ranges.isEmpty() && first <= ranges.last().last + 1) {
    ranges.last().last = qMax(ranges.last().last, last);
    return;
  }
  ranges.append({first, last});
}

}  // namespace

QString buildExcerpt(const QByteArray& data, const QString& name,
                     int maxHits, int maxChars, int* totalLines,
                     int* hits) {
  QVector<qsizetype> starts;
  starts.append(0);
  for (qsizetype i = 0; i < data.size(); ++i) {
    if (data.at(i) == '\n' && i + 1 < data.size()) {
      starts.append(i + 1);
    }
  }
  const int n = int(starts.size());
  const qsizetype total = data.size();
  QVector<int> hitIdx;
  for (int i = 0; i < n; ++i) {
    const qsizetype s = starts.at(i);
    qsizetype e = (i + 1 < n) ? starts.at(i + 1) : total;
    if (e > s && data.at(e - 1) == '\n') {
      --e;
    }
    const QByteArray line = QByteArray::fromRawData(data.constData() + s,
                                                    int(e - s));
    if (isErrorLine(line)) {
      hitIdx.append(i);
    }
  }
  if (totalLines) {
    *totalLines = n;
  }
  if (hits) {
    *hits = int(hitIdx.size());
  }
  if (hitIdx.isEmpty()) {
    return QString();
  }
  QVector<Range> ranges;
  for (int k = 0; k < hitIdx.size() && k < maxHits; ++k) {
    const int i = hitIdx.at(k);
    addRange(ranges, qMax(0, i - kContext), qMin(n - 1, i + kContext));
  }
  QString out;
  out += QStringLiteral("### %1 (errors: %2, lines: %3)\n")
             .arg(name)
             .arg(hitIdx.size())
             .arg(n);
  for (int ri = 0; ri < ranges.size(); ++ri) {
    if (out.size() >= maxChars) {
      out += QStringLiteral("... (생략)\n");
      break;
    }
    if (ri > 0) {
      out += QStringLiteral("...\n");
    }
    const Range& r = ranges.at(ri);
    for (int i = r.first; i <= r.last; ++i) {
      const qsizetype s = starts.at(i);
      qsizetype e = (i + 1 < n) ? starts.at(i + 1) : total;
      if (e > s && data.at(e - 1) == '\n') {
        --e;
      }
      out += QString::number(i + 1) + QStringLiteral("| ") +
             lineText(data, s, e - s) + QLatin1Char('\n');
      if (out.size() >= maxChars) {
        out += QStringLiteral("... (생략)\n");
        break;
      }
    }
  }
  return out;
}

}  // namespace logx
