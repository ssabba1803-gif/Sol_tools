#include "core/EmlDecode.h"

#include <QDateTime>
#include <QRegularExpression>
#include <QStringDecoder>
#include <QStringEncoder>

namespace eml {

QString decodeCharset(const QByteArray& bytes, const QString& charsetIn) {
  const QString cs = charsetIn.trimmed().toLower();
  const bool asciiLike = cs.isEmpty() || cs == QStringLiteral("utf-8") ||
                         cs == QStringLiteral("utf8") ||
                         cs == QStringLiteral("us-ascii");
  QStringDecoder utf8(QStringDecoder::Utf8);
  const QString utf8Text = utf8(bytes);
  if (asciiLike && !utf8.hasError()) {
    return utf8Text;
  }
  if (asciiLike && cs.isEmpty()) {
    QStringDecoder kr("EUC-KR");
    return kr.isValid() ? kr(bytes) : QString::fromLatin1(bytes);
  }
  if (asciiLike) {
    return QString::fromLatin1(bytes);
  }
  if (cs == QStringLiteral("iso-8859-1") ||
      cs == QStringLiteral("latin1") || cs == QStringLiteral("latin-1")) {
    return QString::fromLatin1(bytes);
  }
  const bool isKsc = cs == QStringLiteral("ks_c_5601-1987") ||
                     cs == QStringLiteral("ksc5601");
  const QByteArray csName =
      isKsc ? QByteArray("EUC-KR") : charsetIn.trimmed().toUtf8();
  QStringDecoder dec(csName.constData());
  return dec.isValid() ? dec(bytes) : utf8Text;
}

QByteArray decodeQuotedPrintable(const QByteArray& in) {
  QByteArray out;
  out.reserve(in.size());
  const int n = int(in.size());
  int i = 0;
  while (i < n) {
    const char c = in.at(i);
    if (c != '=') {
      out.append(c);
      ++i;
      continue;
    }
    if (i + 1 < n && in.at(i + 1) == '\n') {
      i += 2;
      continue;
    }
    if (i + 2 < n && in.at(i + 1) == '\r' && in.at(i + 2) == '\n') {
      i += 3;
      continue;
    }
    const bool hex = i + 2 < n && isxdigit(uchar(in.at(i + 1))) &&
                     isxdigit(uchar(in.at(i + 2)));
    if (!hex) {
      out.append(c);
      ++i;
      continue;
    }
    out.append(char(in.mid(i + 1, 2).toInt(nullptr, 16)));
    i += 3;
  }
  return out;
}

namespace {
QByteArray stripBase64(const QByteArray& body) {
  QByteArray clean;
  clean.reserve(body.size());
  for (const char c : body) {
    const bool ok = isalnum(uchar(c)) || c == '+' || c == '/' || c == '=';
    if (ok) {
      clean.append(c);
    }
  }
  return clean;
}
}  // namespace

QByteArray decodeTransfer(const QByteArray& body, const QString& cte) {
  const QString t = cte.trimmed().toLower();
  if (t == QStringLiteral("base64")) {
    return QByteArray::fromBase64(stripBase64(body));
  }
  if (t == QStringLiteral("quoted-printable")) {
    return decodeQuotedPrintable(body);
  }
  return body;
}

QByteArray wrapBase64(const QByteArray& data, int cols) {
  const QByteArray b64 = data.toBase64();
  QByteArray out;
  out.reserve(b64.size() + b64.size() / cols * 2 + 4);
  for (int i = 0; i < b64.size(); i += cols) {
    out.append(b64.mid(i, cols));
    out.append("\r\n");
  }
  return out;
}

qint64 parseRfc2822(const QString& date) {
  QString v = date.trimmed();
  v.remove(QRegularExpression(QStringLiteral("\\([^)]*\\)")));
  v = v.simplified();
  if (v.isEmpty()) {
    return 0;
  }
  QDateTime dt = QDateTime::fromString(v, Qt::RFC2822Date);
  if (!dt.isValid()) {
    dt = QDateTime::fromString(
        v, QStringLiteral("ddd, d MMM yyyy HH:mm:ss zzz"));
  }
  return dt.isValid() ? dt.toMSecsSinceEpoch() : 0;
}

QByteArray percentDecodeBytes(const QByteArray& in) {
  QByteArray out;
  for (int i = 0; i < in.size(); ++i) {
    const char c = in.at(i);
    const bool hex = c == '%' && i + 2 < in.size() &&
                     isxdigit(uchar(in.at(i + 1))) &&
                     isxdigit(uchar(in.at(i + 2)));
    if (hex) {
      out.append(char(in.mid(i + 1, 2).toInt(nullptr, 16)));
      i += 2;
      continue;
    }
    out.append(c);
  }
  return out;
}

QString percentDecode(const QByteArray& in) {
  return QString::fromUtf8(percentDecodeBytes(in));
}

}  // namespace eml
