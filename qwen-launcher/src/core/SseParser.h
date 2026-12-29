#pragma once

#include <QByteArray>
#include <QStringList>

class SseParser {
 public:
  void reset();
  void feed(const QByteArray& chunk, QStringList& deltas, bool& done);
  // Flushes a final line that arrived without a trailing newline.
  void finish(QStringList& deltas, bool& done);
  qsizetype bufferedBytes() const { return m_buf.size(); }
  bool discarding() const { return m_discardLine; }
  // True when a choice reported finish_reason == "length" (cut response).
  bool lengthLimited() const { return m_lengthLimited; }

 private:
  void handleLine(const QByteArray& line, QStringList& deltas, bool& done);
  QByteArray m_buf;
  bool m_discardLine = false;
  bool m_lengthLimited = false;
};
