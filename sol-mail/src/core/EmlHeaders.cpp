#include "core/EmlHeaders.h"

#include <QRegularExpression>

#include "core/EmlDecode.h"

namespace eml {

bool splitHeaderBody(const QByteArray& raw, QByteArray* headerBlock,
                     QByteArray* body) {
  int idx = int(raw.indexOf("\r\n\r\n"));
  int sep = 4;
  if (idx < 0) {
    idx = int(raw.indexOf("\n\n"));
    sep = 2;
  }
  if (idx < 0) {
    *headerBlock = raw;
    body->clear();
    return false;
  }
  *headerBlock = raw.left(idx);
  *body = raw.mid(idx + sep);
  return true;
}

QList<Header> parseHeaders(const QByteArray& headerBlock) {
  QList<Header> out;
  const QString text = QString::fromUtf8(headerBlock);
  const QStringList lines = text.split(QLatin1Char('\n'));
  for (const QString& rawLine : lines) {
    QString line = rawLine;
    if (line.endsWith(QLatin1Char('\r'))) {
      line.chop(1);
    }
    if (line.isEmpty()) {
      continue;
    }
    const bool cont =
        line.startsWith(QLatin1Char(' ')) || line.startsWith(QLatin1Char('\t'));
    if (cont && !out.isEmpty()) {
      out.last().value.append(QLatin1Char(' ') + line.trimmed());
      continue;
    }
    const int colon = int(line.indexOf(QLatin1Char(':')));
    if (colon <= 0) {
      continue;
    }
    Header h;
    h.key = line.left(colon).trimmed().toLower();
    h.value = line.mid(colon + 1).trimmed();
    out.append(h);
  }
  return out;
}

QString headerValue(const QList<Header>& headers, const QString& key) {
  const QString k = key.toLower();
  for (const Header& h : headers) {
    if (h.key == k) {
      return h.value;
    }
  }
  return QString();
}

QString decodeRfc2047(const QString& input) {
  static const QRegularExpression word(
      QStringLiteral("=\\?([^?\\s]+)\\?([bBqQ])\\?([^?\\s]*)\\?="));
  QString out;
  int last = 0;
  bool prevWasWord = false;
  auto it = word.globalMatch(input);
  while (it.hasNext()) {
    const QRegularExpressionMatch m = it.next();
    QString between = input.mid(last, int(m.capturedStart()) - last);
    if (!(prevWasWord && between.trimmed().isEmpty())) {
      out += between;
    }
    const QByteArray cs = m.captured(1).toUtf8();
    const QChar enc = m.captured(2).at(0).toUpper();
    QByteArray payload = m.captured(3).toLatin1();
    if (enc == QLatin1Char('Q')) {
      payload.replace('_', ' ');
    }
    const QByteArray bytes = enc == QLatin1Char('B')
                                 ? QByteArray::fromBase64(payload)
                                 : decodeQuotedPrintable(payload);
    out += decodeCharset(bytes, QString::fromLatin1(cs));
    last = int(m.capturedEnd());
    prevWasWord = true;
    between.clear();
  }
  out += input.mid(last);
  return out;
}

}  // namespace eml
