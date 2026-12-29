#include "core/EmlHeaders.h"

#include "core/EmlDecode.h"

namespace eml {

namespace {

QHash<QString, QString> parseParams(const QString& rest) {
  QHash<QString, QString> params;
  const QStringList parts = rest.split(QLatin1Char(';'));
  for (int i = 1; i < parts.size(); ++i) {
    const QString p = parts.at(i).trimmed();
    const int eq = int(p.indexOf(QLatin1Char('=')));
    if (eq <= 0) {
      continue;
    }
    const QString key = p.left(eq).trimmed().toLower();
    QString val = p.mid(eq + 1).trimmed();
    if (val.size() >= 2 && val.startsWith(QLatin1Char('"')) &&
        val.endsWith(QLatin1Char('"'))) {
      val = val.mid(1, val.size() - 2);
    }
    if (key.endsWith(QLatin1Char('*'))) {
      const QString baseKey = key.left(key.size() - 1);
      const bool hasCs = val.contains(QStringLiteral("''"));
      params.insert(baseKey, hasCs ? decodeRfc2231(val.toUtf8())
                                   : percentDecode(val.toUtf8()));
      continue;
    }
    params.insert(key, val);
  }
  return params;
}

}  // namespace

ContentType parseContentType(const QString& value) {
  ContentType ct;
  const QString v = value.trimmed().isEmpty()
                        ? QStringLiteral("text/plain")
                        : value.trimmed();
  const QString first = v.section(QLatin1Char(';'), 0, 0).trimmed().toLower();
  const QStringList ts = first.split(QLatin1Char('/'));
  ct.type = ts.value(0).trimmed();
  ct.subtype = ts.value(1).trimmed();
  if (ct.type.isEmpty()) {
    ct.type = QStringLiteral("text");
  }
  if (ct.subtype.isEmpty()) {
    ct.subtype = QStringLiteral("plain");
  }
  ct.params = parseParams(v);
  return ct;
}

QString decodeRfc2231(const QByteArray& rawValue) {
  const QString val = QString::fromLatin1(rawValue);
  const int q1 = int(val.indexOf(QStringLiteral("''")));
  if (q1 < 0) {
    return percentDecode(rawValue);
  }
  const QString cs = val.left(q1);
  const QByteArray bytes = percentDecodeBytes(val.mid(q1 + 2).toLatin1());
  return decodeCharset(bytes, cs);
}

Disposition parseDisposition(const QString& value) {
  Disposition d;
  const QString v = value.trimmed();
  d.type = v.section(QLatin1Char(';'), 0, 0).trimmed().toLower();
  const QHash<QString, QString> p = parseParams(v);
  d.filename = p.value(QStringLiteral("filename"));
  if (d.filename.contains(QStringLiteral("=?"))) {
    d.filename = decodeRfc2047(d.filename);
  }
  return d;
}

}  // namespace eml
