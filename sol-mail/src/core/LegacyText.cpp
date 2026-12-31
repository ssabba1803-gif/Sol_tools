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
  QStringDecoder cp949("windows-949");
  if (cp949.isValid()) {
    return cp949(bytes);
  }
  QStringDecoder ms949("CP949");
  if (ms949.isValid()) {
    return ms949(bytes);
  }
  QStringDecoder euckr("EUC-KR");
  if (euckr.isValid()) {
    return euckr(bytes);
  }
  return QString::fromLocal8Bit(bytes);
#endif
}

bool isValidCp949(const QByteArray& bytes) {
  const int n = int(bytes.size());
  int i = 0;
  while (i < n) {
    const uchar b = uchar(bytes.at(i));
    if (b < 0x80) {
      ++i;
      continue;
    }
    if (b == 0x80 || b == 0xFF || i + 1 >= n) {
      return false;
    }
    const uchar t = uchar(bytes.at(i + 1));
    // CP949(UHC) 메일: lead 0x81-0xC6은 ASCII 영문 또는 0x81-0xFE trail을,
    // lead 0xC7-0xFE은 0xA1-0xFE trail만 받는다.
    const bool asciiTrail =
        (t >= 0x41 && t <= 0x5A) || (t >= 0x61 && t <= 0x7A);
    const bool highTrail = t >= 0x81 && t <= 0xFE;
    const bool uhcLead = b <= 0xC6;
    const bool trailOk = uhcLead ? (asciiTrail || highTrail)
                                 : (t >= 0xA1 && t <= 0xFE);
    if (!trailOk) {
      return false;
    }
    i += 2;
  }
  return true;
}

QString recoverBrokenUtf8(const QByteArray& bytes) {
  const QString latin = QString::fromLatin1(bytes);
  if (!isValidCp949(bytes)) {
    return latin;
  }
  const QString cp = decodeCp949(bytes);
  return cp.count(QChar(0xFFFD)) <= latin.count(QChar(0xFFFD)) ? cp : latin;
}

}  // namespace legacytext
