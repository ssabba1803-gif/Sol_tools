#include "core/SseParser.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace {

constexpr qsizetype kMaxLineBytes = 2 * 1024 * 1024;  // hostile-line cap
constexpr int kMaxJsonDepth = 64;

// Cheap pre-scan: reject absurdly nested JSON before Qt's parser sees it.
bool tooDeep(const QByteArray& p) {
  int depth = 0;
  bool inStr = false;
  bool esc = false;
  for (const char c : p) {
    if (esc) {
      esc = false;
      continue;
    }
    if (c == '\\' && inStr) {
      esc = true;
      continue;
    }
    if (c == '"') {
      inStr = !inStr;
      continue;
    }
    if (inStr) {
      continue;
    }
    depth += (c == '{' || c == '[') ? 1 : 0;
    if (depth > kMaxJsonDepth) {
      return true;
    }
    if ((c == '}' || c == ']') && depth > 0) {
      --depth;
    }
  }
  return false;
}

}  // namespace

void SseParser::reset() {
  m_buf.clear();
  m_discardLine = false;
  m_lengthLimited = false;
}

void SseParser::finish(QStringList& deltas, bool& done) {
  if (m_buf.isEmpty()) return;
  const QByteArray line = m_buf;
  m_buf.clear();
  if (m_discardLine) {
    m_discardLine = false;
    return;
  }
  QByteArray trimmed = line;
  if (trimmed.endsWith('\r')) trimmed.chop(1);
  handleLine(trimmed, deltas, done);
}

void SseParser::feed(const QByteArray& chunk, QStringList& deltas,
                     bool& done) {
  m_buf.append(chunk);
  qsizetype start = 0;
  while (true) {
    const qsizetype idx = m_buf.indexOf('\n', start);
    if (idx < 0) {
      break;
    }
    if (m_discardLine) {
      m_discardLine = false;
      start = idx + 1;
      continue;
    }
    QByteArray line = m_buf.mid(int(start), int(idx - start));
    start = idx + 1;
    if (line.endsWith('\r')) {
      line.chop(1);
    }
    handleLine(line, deltas, done);
  }
  if (start > 0) {
    m_buf.remove(0, int(start));
  }
  if (m_buf.size() > kMaxLineBytes) {
    m_buf.clear();
    m_discardLine = true;
  }
}

void SseParser::handleLine(const QByteArray& line, QStringList& deltas,
                           bool& done) {
  const QByteArray t = line.trimmed();
  if (t.isEmpty() || t.startsWith(':')) {
    return;
  }
  QByteArray payload;
  if (t.startsWith("data:")) {
    payload = t.mid(5).trimmed();
  } else if (t.startsWith('{')) {
    payload = t;  // tolerate non-SSE single JSON line
  } else {
    return;
  }
  if (payload == "[DONE]") {
    done = true;
    return;
  }
  if (payload.isEmpty() || tooDeep(payload)) {
    return;
  }
  const QJsonDocument doc = QJsonDocument::fromJson(payload);
  if (!doc.isObject()) {
    return;
  }
  const QJsonObject obj = doc.object();
  const QJsonArray choices = obj.value("choices").toArray();
  if (choices.isEmpty()) {
    return;
  }
  const QJsonObject c0 = choices.at(0).toObject();
  if (c0.value("finish_reason").toString() == QLatin1String("length")) {
    m_lengthLimited = true;
  }
  QString text = c0.value("delta").toObject().value("content").toString();
  if (text.isEmpty()) {
    text = c0.value("message").toObject().value("content").toString();
  }
  if (text.isEmpty()) {
    text = c0.value("text").toString();
  }
  if (!text.isEmpty()) {
    deltas.append(text);
  }
}
