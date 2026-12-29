#include "core/LogExtractor.h"

#include <QIODevice>
#include <QVector>

#include "core/TextDecode.h"
namespace logx {
namespace {
constexpr int kContext = 3;
constexpr int kMaxLineChars = 320;
struct LineBuf {
  int no;
  QByteArray raw;
};
QString lineText(const QByteArray& raw) {
  QString s = textx::decodeBytes(raw);
  if (s.endsWith(QLatin1Char('\r'))) {
    s.chop(1);
  }
  if (s.size() > kMaxLineChars) {
    s = s.left(kMaxLineChars) + QStringLiteral(" …");
  }
  return s;
}
// Single-pass chunk scanner: keeps only the +-3 line window per hit, so even
// a huge log never needs to be loaded into memory at once.
class Scanner {
 public:
  Scanner(int maxHits, int maxChars)
      : m_maxHits(maxHits), m_maxChars(maxChars) {}
  void line(const QByteArray& raw) {
    ++m_total;
    const bool hit = isErrorLine(raw);
    if (hit) {
      ++m_hits;
    }
    const bool newRange = hit && m_emitted < m_maxHits && !m_truncated;
    if (newRange) {
      for (const LineBuf& b : m_ring) {
        emitLine(b.no, b.raw);
      }
      emitLine(m_total, raw);
      ++m_emitted;
      m_after = qMax(m_after, kContext);
    } else if (m_after > 0 && !m_truncated) {
      emitLine(m_total, raw);
      --m_after;
    }
    m_ring.append({m_total, raw});
    if (m_ring.size() > kContext) {
      m_ring.removeFirst();
    }
  }
  QString finish(const QString& name) const {
    if (m_hits <= 0) {
      return QString();
    }
    QString out = QStringLiteral("### %1 (errors: %2, lines: %3)\n")
                      .arg(name)
                      .arg(m_hits)
                      .arg(m_total);
    out += m_body;
    if (m_truncated) {
      out += QStringLiteral("... (생략)\n");
    }
    return out;
  }
  int totalLines() const { return m_total; }
  int hits() const { return m_hits; }
 private:
  void emitLine(int no, const QByteArray& raw) {
    if (no <= m_lastEmitted || m_truncated) {
      return;
    }
    if (m_lastEmitted > 0 && no > m_lastEmitted + 1) {
      m_body += QStringLiteral("...\n");
    }
    m_body += QString::number(no) + QStringLiteral("| ") + lineText(raw) +
              QLatin1Char('\n');
    m_lastEmitted = no;
    if (m_body.size() >= m_maxChars) {
      m_truncated = true;
    }
  }
  int m_maxHits = 60;
  int m_maxChars = 4000;
  int m_total = 0;
  int m_hits = 0;
  int m_emitted = 0;
  int m_after = 0;
  int m_lastEmitted = 0;
  bool m_truncated = false;
  QVector<LineBuf> m_ring;
  QString m_body;
};
}  // namespace
QString buildExcerptStream(QIODevice& dev, const QString& name, int maxHits,
                           int maxChars, int* totalLines, int* hits) {
  Scanner sc(maxHits, maxChars);
  QByteArray carry;
  constexpr qint64 kChunk = 256 * 1024;
  bool anyByte = false;
  while (!dev.atEnd()) {
    const QByteArray chunk = dev.read(kChunk);
    if (chunk.isEmpty()) {
      break;
    }
    anyByte = true;
    carry.append(chunk);
    int lineStart = 0;
    while (true) {
      const int idx = int(carry.indexOf('\n', lineStart));
      if (idx < 0) {
        break;
      }
      QByteArray raw = carry.mid(lineStart, idx - lineStart);
      raw.chop(raw.endsWith('\r') ? 1 : 0);
      sc.line(raw);
      lineStart = idx + 1;
    }
    if (lineStart > 0) {
      carry.remove(0, lineStart);
    }
  }
  if (!carry.isEmpty()) {
    carry.chop(carry.endsWith('\r') ? 1 : 0);
    sc.line(carry);
  }
  if (!anyByte) {
    sc.line(QByteArray());
  }
  if (totalLines) {
    *totalLines = sc.totalLines();
  }
  if (hits) {
    *hits = sc.hits();
  }
  return sc.finish(name);
}
}  // namespace logx