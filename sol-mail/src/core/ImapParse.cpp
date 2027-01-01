#include "core/ImapParse.h"

#include <QRegularExpression>
#include <QStringList>

#include <algorithm>

namespace {

void setText(QString* out, const QString& value) {
  if (out) {
    *out = value;
  }
}

}  // namespace

bool imapReplyOk(const QByteArray& resp, const QByteArray& tag,
                 QString* text) {
  const QByteArray suffix = QByteArrayLiteral("\r\n") + tag +
                            QByteArrayLiteral(" ");
  int start = resp.lastIndexOf(suffix);
  if (start >= 0) {
    start += 2;
  }
  if (start < 0 && resp.startsWith(tag + QByteArrayLiteral(" "))) {
    start = 0;
  }
  if (start < 0) {
    setText(text, QString());
    return false;
  }
  const QByteArray line = resp.mid(start).trimmed();
  const QByteArray rest = line.mid(tag.size() + 1).trimmed();
  const int sp = rest.indexOf(' ');
  const QByteArray status = sp < 0 ? rest : rest.left(sp);
  const QByteArray detail = sp < 0 ? QByteArray() : rest.mid(sp + 1);
  setText(text, QString::fromUtf8(detail).trimmed());
  return status.compare("OK", Qt::CaseInsensitive) == 0;
}

bool imapParseUidValidity(const QByteArray& resp, qint64* out) {
  const QString s = QString::fromLatin1(resp);
  const QRegularExpression re(
      QStringLiteral("\\[UIDVALIDITY\\s+(\\d+)\\]"),
      QRegularExpression::CaseInsensitiveOption);
  const QRegularExpressionMatch m = re.match(s);
  if (!m.hasMatch()) {
    return false;
  }
  bool ok = false;
  const qint64 v = m.captured(1).toLongLong(&ok);
  if (!ok || v <= 0) {
    return false;
  }
  if (out) {
    *out = v;
  }
  return true;
}

QVector<quint32> imapParseSearch(const QByteArray& resp) {
  QVector<quint32> out;
  const QList<QByteArray> lines = resp.split('\n');
  for (const QByteArray& rawLine : lines) {
    const QByteArray line = rawLine.trimmed();
    if (!line.toUpper().startsWith("* SEARCH")) {
      continue;
    }
    const QList<QByteArray> parts = line.mid(8).split(' ');
    for (const QByteArray& p : parts) {
      bool ok = false;
      const quint32 v = p.toUInt(&ok);
      if (!ok) {
        continue;
      }
      if (!out.contains(v)) {
        out.append(v);
      }
    }
  }
  std::sort(out.begin(), out.end());
  return out;
}
