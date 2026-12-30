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

}  // namespace legacytext
