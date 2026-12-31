#pragma once

#include <QByteArray>
#include <QString>

// Korean legacy charset helpers. Official Qt 6.8 Windows builds have no
// ICU codecs, so CP949/EUC-KR decoding uses MultiByteToWideChar(949) there.
namespace legacytext {

// True for Korean legacy names: euc-kr, cp949, uhc, ms949, ks_c_5601-*.
bool isKoreanLegacyCharset(const QString& charset);

// Decode bytes as CP949 (a superset of EUC-KR).
QString decodeCp949(const QByteArray& bytes);

// True when every byte forms a valid CP949(UHC) sequence (ASCII + lead and
// trail pairs; lead 0x81-0xC6 takes ASCII-letter or 0x81-0xFE trails,
// lead 0xC7-0xFE takes 0xA1-0xFE trails).
bool isValidCp949(const QByteArray& bytes);

// charset=utf-8 이지만 UTF-8로 깨진 바이트: CP949로 온전히 읽히고
// 대체문자(U+FFFD)가 Latin1보다 적거나 같으면 CP949, 아니면 Latin1.
QString recoverBrokenUtf8(const QByteArray& bytes);

}  // namespace legacytext
