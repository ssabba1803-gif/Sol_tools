#include "core/TextDecode.h"

#include <QStringConverter>
#include <QStringDecoder>
#include <cerrno>

#ifndef Q_OS_WIN
#include <iconv.h>
#endif

namespace textx {

namespace {

bool decodedUtf8(const QByteArray& data, QString* out) {
  QStringDecoder dec(QStringDecoder::Utf8);
  const QString s = dec.decode(data);
  if (dec.hasError()) {
    return false;
  }
  *out = s;
  return true;
}

#ifndef Q_OS_WIN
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

}  // namespace

bool isValidUtf8(const QByteArray& data) {
  QString tmp;
  return decodedUtf8(data, &tmp);
}

QString decodeBytes(const QByteArray& data) {
  if (data.isEmpty()) {
    return QString();
  }
  QString s;
  if (decodedUtf8(data, &s)) {
    return s;
  }
#ifdef Q_OS_WIN
  return QString::fromLocal8Bit(data);
#else
  if (iconvToUtf8(data, "CP949", &s)) {
    return s;
  }
  if (iconvToUtf8(data, "EUC-KR", &s)) {
    return s;
  }
  return QString::fromLocal8Bit(data);
#endif
}

}  // namespace textx
