#pragma once

#include <QByteArray>
#include <QStringList>

class SseParser {
 public:
  void reset();
  void feed(const QByteArray& chunk, QStringList& deltas, bool& done);
  qsizetype bufferedBytes() const { return m_buf.size(); }
  bool discarding() const { return m_discardLine; }

 private:
  void handleLine(const QByteArray& line, QStringList& deltas, bool& done);
  QByteArray m_buf;
  bool m_discardLine = false;
};
