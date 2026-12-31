#include "Check.h"
#include "core/EmlDecode.h"
#include "core/EmlParser.h"
#include "core/LegacyText.h"

// CP949 바이트("안녕하세요")가 charset=utf-8로 잘못 적힌 옛 한글 메일 복구.
int runEmlCharsetTests() {
  const QByteArray cpHello("\xBE\xC8\xB3\xE7\xC7\xCF\xBC\xBC\xBF\xE4", 10);
  CHECK(legacytext::decodeCp949(cpHello) == QStringLiteral("안녕하세요"));
  CHECK(eml::decodeCharset(cpHello, QStringLiteral("utf-8")) ==
        QStringLiteral("안녕하세요"));
  CHECK(eml::decodeCharset(cpHello, QStringLiteral("UTF-8")) ==
        QStringLiteral("안녕하세요"));
  CHECK(eml::decodeCharset(cpHello, QStringLiteral("us-ascii")) ==
        QStringLiteral("안녕하세요"));
  CHECK(legacytext::isValidCp949(cpHello));
  // 일부가 손상된 UTF-8 한글은 CP949 바이트로도 성립하지 않아 Latin1 유지.
  QByteArray broken("안녕하세요");
  broken[4] = '\0';
  CHECK(!legacytext::isValidCp949(broken));
  CHECK(eml::decodeCharset(broken, QStringLiteral("utf-8")) ==
        QString::fromLatin1(broken));
  // CP949로도 성립하지 않으면(0x80·0xFF) Latin1 그대로 둔다.
  const QByteArray junk("\xBC\x84\x80\xFF", 4);
  CHECK(!legacytext::isValidCp949(junk));
  CHECK(legacytext::recoverBrokenUtf8(junk) == QString::fromLatin1(junk));

  // CP949(UHC) 확장 쌍: ASCII 영문 trail도 유효해 복구되어야 한다.
  const QByteArray uhcA141("\xA1\x41", 2);  // U+C8A5 (좥)
  const QByteArray uhcA161("\xA1\x61", 2);  // U+C8C2 (죂)
  const QByteArray uhcPhep("\xBC\x84", 2);  // U+D3B2 (펲)
  CHECK(legacytext::isValidCp949(uhcA141));
  CHECK(legacytext::isValidCp949(uhcA161));
  CHECK(legacytext::isValidCp949(uhcPhep));
  CHECK(legacytext::recoverBrokenUtf8(uhcA141) == QString(QChar(0xC8A5)));
  CHECK(legacytext::recoverBrokenUtf8(uhcA161) == QString(QChar(0xC8C2)));
  CHECK(legacytext::recoverBrokenUtf8(uhcPhep) == QString(QChar(0xD3B2)));
  CHECK(eml::decodeCharset(uhcPhep, QStringLiteral("utf-8")) ==
        QString(QChar(0xD3B2)));

  // 실제 .eml: 제목(RFC2047)과 본문(base64) 모두 CP949 바이트, charset=utf-8.
  const QByteArray emlBytes =
      "From: old@hanmail.net\r\n"
      "To: me@x.com\r\n"
      "Subject: =?utf-8?B?" +
      cpHello.toBase64() +
      "?=\r\n"
      "Date: Mon, 01 Jan 2007 09:00:00 +0900\r\n"
      "Content-Type: text/plain; charset=utf-8\r\n"
      "Content-Transfer-Encoding: base64\r\n"
      "\r\n" +
      cpHello.toBase64() + "\r\n";
  const RawMail m = eml::Parser::parse(emlBytes, QStringLiteral("old.eml"));
  CHECK(m.subject == QStringLiteral("안녕하세요"));
  CHECK(m.bodyText.contains(QStringLiteral("안녕하세요")));
  CHECK(!m.bodyText.contains(QChar(0xFFFD)));
  return g_failures;
}
