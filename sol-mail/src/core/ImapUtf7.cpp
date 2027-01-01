#include "core/ImapParse.h"

#include <QByteArray>
#include <QChar>

// Modified UTF-7 (RFC 3501 §5.1.3) folder names: "&" starts a base64 block
// of UTF-16BE code units that ends with "-". A literal "&-" means "&".
QString imapDecodeUtf7(const QString& raw) {
  QString out;
  int i = 0;
  while (i < raw.size()) {
    const QChar ch = raw.at(i);
    if (ch != QLatin1Char('&')) {
      out.append(ch);
      ++i;
      continue;
    }
    const int dash = raw.indexOf(QLatin1Char('-'), i + 1);
    if (dash < 0) {
      out.append(ch);
      ++i;
      continue;
    }
    if (dash == i + 1) {
      out.append(QLatin1Char('&'));
      i = dash + 1;
      continue;
    }
    QString b64 = raw.mid(i + 1, dash - i - 1);
    b64.replace(QLatin1Char(','), QLatin1Char('/'));
    const int rem = b64.size() % 4;
    if (rem == 2) {
      b64 += QStringLiteral("==");
    } else if (rem == 3) {
      b64 += QStringLiteral("=");
    } else if (rem == 1) {
      out.append(ch);
      ++i;
      continue;
    }
    const QByteArray bytes = QByteArray::fromBase64(b64.toLatin1());
    const int units = bytes.size() / 2;
    QString decoded;
    decoded.reserve(units);
    for (int k = 0; k < units; ++k) {
      const int hi = uchar(bytes.at(2 * k));
      const int lo = uchar(bytes.at(2 * k + 1));
      decoded.append(QChar((hi << 8) | lo));
    }
    out.append(decoded);
    i = dash + 1;
  }
  return out;
}
