#include "core/TextDecode.h"

#include <QStringConverter>
#include <QStringDecoder>
#include <cerrno>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <iconv.h>
#endif

namespace textx {

namespace {

bool hasBom(const QByteArray& data, uchar b0, uchar b1) {
  return data.size() >= 2 && uchar(data.at(0)) == b0 &&
         uchar(data.at(1)) == b1;
}

bool decodedUtf8(const QByteArray& data, QString* out) {
  QStringDecoder dec(QStringDecoder::Utf8);
  const QString s = dec.decode(data);
  if (dec.hasError()) {
    return false;
  }
  *out = s;
  return true;
}

#ifdef Q_OS_WIN
// Official Qt 6.8 Windows builds ship without ICU, so QStringDecoder
// cannot open legacy CP949/EUC-KR codecs. Use the OS codepage directly.
QString decodeCp949Win(const QByteArray& data) {
  const int n = MultiByteToWideChar(949, 0, data.constData(), int(data.size()),
                                    nullptr, 0);
  if (n <= 0) {
    return QString::fromLocal8Bit(data);
  }
  QString out(n, Qt::Uninitialized);
  MultiByteToWideChar(949, 0, data.constData(), int(data.size()),
                      reinterpret_cast<wchar_t*>(out.data()), n);
  return out;
}
#else
bool iconvToUtf8(const QByteArray& in, const char* from, QString* out) {
  iconv_t cd = iconv_open("UTF-8", from);
  if (cd == reinterpret_cast<iconv_t>(-1)) {
    return false;
  }
  QByteArray buf(in.size() * 3 + 32, Qt::Uninitialized);
  char* inp = const_cast<char*>(in.constData());
  size_t inLeft = size_t(in.size());
  char* outp = buf.data();
  size_t outLeft = size_t(buf.size());
  while (inLeft > 0 && outLeft >= 4) {
    const size_t r = iconv(cd, &inp, &inLeft, &outp, &outLeft);
    if (r != size_t(-1)) {
      break;
    }
    if (errno == E2BIG) {
      break;
    }
    // Broken sequence: emit U+FFFD and skip one byte instead of crashing.
    *outp++ = '\xEF';
    *outp++ = '\xBF';
    *outp++ = '\xBD';
    outLeft -= 3;
    ++inp;
    --inLeft;
    iconv(cd, nullptr, nullptr, nullptr, nullptr);
  }
  const qsizetype used = qsizetype(outp - buf.data());
  iconv_close(cd);
  *out = QString::fromUtf8(buf.constData(), int(used));
  return true;
}
#endif

QString decodeCp949Fallback(const QByteArray& data) {
#ifdef Q_OS_WIN
  return decodeCp949Win(data);
#else
  QString s;
  if (iconvToUtf8(data, "CP949", &s)) {
    return s;
  }
  if (iconvToUtf8(data, "EUC-KR", &s)) {
    return s;
  }
  return QString::fromLocal8Bit(data);
#endif
}

}  // namespace

bool isValidUtf8(const QByteArray& data) {
  QString tmp;
  return decodedUtf8(data, &tmp);
}

bool looksBinary(const QByteArray& data) {
  if (hasBom(data, 0xFF, 0xFE) || hasBom(data, 0xFE, 0xFF)) {
    return false;  // UTF-16 text with BOM
  }
  const int n = int(qMin<qsizetype>(data.size(), 4096));
  int ctrl = 0;
  for (int i = 0; i < n; ++i) {
    const unsigned char c = uchar(data.at(i));
    if (c == 0) {
      return true;
    }
    const bool textCtrl = c == '\t' || c == '\n' || c == '\r' ||
                          c == '\f' || c == '\b' || c == 27;
    if (c < 0x20 && !textCtrl) {
      ++ctrl;
    }
  }
  return n > 0 && ctrl * 20 > n;  // more than 5% control bytes
}

QString decodeBytes(const QByteArray& data) {
  if (data.isEmpty()) {
    return QString();
  }
  if (hasBom(data, 0xFF, 0xFE)) {
    QStringDecoder dec(QStringDecoder::Utf16LE);
    return dec(data.mid(2));
  }
  if (hasBom(data, 0xFE, 0xFF)) {
    QStringDecoder dec(QStringDecoder::Utf16BE);
    return dec(data.mid(2));
  }
  QString s;
  if (!decodedUtf8(data, &s)) {
    return decodeCp949Fallback(data);
  }
  if (s.startsWith(QChar(0xFEFF))) {
    s.remove(0, 1);
  }
  return s;
}

}  // namespace textx
