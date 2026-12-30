#include "core/LegacyText.h"

#include <QStringDecoder>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace legacytext {

bool isKoreanLegacyCharset(const QString& charset) {
  const QString c = charset.trimmed().toLower();
  return c == QStringLiteral("euc-kr") || c == QStringLiteral("euckr") ||
         c == QStringLiteral("cp949") || c == QStringLiteral("ms949") ||
         c == QStringLiteral("uhc") || c == QStringLiteral("korean") ||
         c == QStringLiteral("ksc5601") || c == QStringLiteral("ksc_5601") ||
         c == QStringLiteral("ks_c_5601-1987") ||
         c == QStringLiteral("ks_c_5601-1989") ||
         c == QStringLiteral("ks_c_5601") ||
         c == QStringLiteral("windows-949") ||
         c == QStringLiteral("x-windows-949");
}

QString decodeCp949(const QByteArray& bytes) {
  if (bytes.isEmpty()) {
    return QString();
  }
#ifdef Q_OS_WIN
  const int n = MultiByteToWideChar(949, 0, bytes.constData(),
                                    int(bytes.size()), nullptr, 0);
  if (n <= 0) {
    return QString::fromLatin1(bytes);
  }
  QString out(n, Qt::Uninitialized);
  MultiByteToWideChar(949, 0, bytes.constData(), int(bytes.size()),
                      reinterpret_cast<wchar_t*>(out.data()), n);
  return out;
#else
  QStringDecoder cp949("CP949");
  if (cp949.isValid()) {
    return cp949(bytes);
  }
  QStringDecoder euckr("EUC-KR");
  if (euckr.isValid()) {
    return euckr(bytes);
  }
  return QString::fromLocal8Bit(bytes);
#endif
}

}  // namespace legacytext
