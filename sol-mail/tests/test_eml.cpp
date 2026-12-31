#include <QDateTime>
#include <QVector>

#include "Check.h"
#include "SampleMails.h"
#include "core/EmlDecode.h"
#include "core/EmlHeaders.h"
#include "core/EmlParser.h"
#include "core/EmlWriter.h"
#include "core/LegacyText.h"
#include "core/Sha256.h"
#include "core/TextUtil.h"

int runEmlCharsetTests();

int main() {
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  const QByteArray raw = sample::emlImportant(now - 3600 * 1000);
  const RawMail m = eml::Parser::parse(raw, QStringLiteral("test.eml"));
  CHECK(m.subject == QStringLiteral("FPGA 타이밍 에러 분석 요청"));
  CHECK(m.fromName == QStringLiteral("김과장"));
  CHECK(m.fromAddr == QStringLiteral("kim.chang@lgdisplay.com"));
  CHECK(m.to.size() == 1 && m.to.first().contains(QStringLiteral("서형솔")));
  CHECK(m.sentAt > 0);
  CHECK(m.bodyHtml.contains(QStringLiteral("Setup 위반")));
  CHECK(m.bodyHtml.contains(QStringLiteral("cid:fig1")));
  CHECK(m.bodyText.contains(QStringLiteral("Setup 위반")));
  CHECK(m.attachments.size() == 5);
  bool foundInline = false;
  bool foundLog = false;
  bool foundPdf = false;
  bool foundV = false;
  bool foundThumb = false;
  for (const RawAttachment& a : m.attachments) {
    if (a.name == QStringLiteral("timing_wave.png")) {
      foundInline = a.inlineDisp && a.contentId == QStringLiteral("fig1") &&
                    a.data.startsWith("\x89PNG");
    }
    if (a.name == QStringLiteral("timing_log.txt")) {
      foundLog = a.data.startsWith("setup violation");
    }
    if (a.name == QStringLiteral("report.pdf")) {
      foundPdf = a.data.startsWith("%PDF");
    }
    if (a.name == QStringLiteral("notes.v")) {
      foundV = a.data.contains("module fpga_top");
    }
    if (a.name == QStringLiteral("wave_zoom.png")) {
      foundThumb = a.data.startsWith("\x89PNG");
    }
  }
  CHECK(foundInline && foundLog && foundPdf && foundV && foundThumb);

  // RFC2047, RFC2231, quoted-printable, charsets.
  CHECK(eml::decodeRfc2047(QStringLiteral("=?UTF-8?B?7JWE7J207L2Y?=")) ==
        QStringLiteral("아이콘"));
  CHECK(eml::decodeRfc2047(QStringLiteral("=?EUC-KR?Q?=C7=D1=B1=DB?=")) ==
        QStringLiteral("한글"));
  // Korean legacy charsets + charset-less CP949 fallback (all platforms).
  const QByteArray cp("\xBE\xC8\xB3\xE7", 4);
  CHECK(legacytext::isKoreanLegacyCharset(QStringLiteral("EUC-KR")));
  CHECK(legacytext::isKoreanLegacyCharset(QStringLiteral("CP949")));
  CHECK(legacytext::isKoreanLegacyCharset(QStringLiteral("ks_c_5601-1987")));
  CHECK(!legacytext::isKoreanLegacyCharset(QStringLiteral("utf-8")));
  CHECK(legacytext::decodeCp949(QByteArray()).isEmpty());
  CHECK(eml::decodeCharset(cp, QStringLiteral("euc-kr")) ==
        QStringLiteral("안녕"));
  CHECK(eml::decodeCharset(cp, QStringLiteral("ks_c_5601-1987")) ==
        QStringLiteral("안녕"));
  CHECK(eml::decodeCharset(cp, QStringLiteral("cp949")) ==
        QStringLiteral("안녕"));
  CHECK(eml::decodeCharset(cp, QString()) == QStringLiteral("안녕"));
  CHECK(eml::decodeQuotedPrintable("a=20b=\r\nc=3D") == "a bc=");
  const eml::Disposition d = eml::parseDisposition(
      QStringLiteral("attachment; filename*=UTF-8''%ED%95%9C%EA%B8%80.txt"));
  CHECK(d.type == QStringLiteral("attachment"));
  CHECK(d.filename == QStringLiteral("한글.txt"));
  const eml::ContentType ct = eml::parseContentType(
      QStringLiteral("text/html; charset=\"UTF-8\""));
  CHECK(ct.type == QStringLiteral("text") &&
        ct.charset() == QStringLiteral("UTF-8"));

  const eml::Address a =
      eml::parseAddress(QStringLiteral("=?UTF-8?B?6rmA6rO87J6l?= <k@x.com>"));
  CHECK(a.name == QStringLiteral("김과장") && a.addr == QStringLiteral("k@x.com"));

  // Plain text-only mail and header unfolding.
  const QByteArray plain =
      "From: a@b.com\r\nTo: c@d.com\r\nSubject: hello\r\n"
      "Received: from x\r\n by y\r\nDate: Wed, 30 Dec 2026 09:00:00 +0900\r\n"
      "Content-Type: text/plain; charset=UTF-8\r\n\r\nbody line\r\n";
  const RawMail pm = eml::Parser::parse(plain, QStringLiteral("p.eml"));
  CHECK(pm.subject == QStringLiteral("hello"));
  CHECK(pm.bodyText.trimmed() == QStringLiteral("body line"));
  CHECK(pm.bodyHtml.isEmpty());

  // EmlWriter roundtrip -> standard .eml that parses back identically.
  MailDetail detail;
  detail.row.messageId = m.messageId;
  detail.row.subject = m.subject;
  detail.row.fromName = m.fromName;
  detail.row.fromAddr = m.fromAddr;
  detail.row.toAddrs = m.to.join(QStringLiteral(", "));
  detail.row.sentAt = m.sentAt;
  detail.bodyHtml = m.bodyHtml;
  detail.bodyText = m.bodyText;
  QVector<QByteArray> attData;
  for (const RawAttachment& ra : m.attachments) {
    AttachmentRow row;
    row.name = ra.name;
    row.mime = ra.mime;
    row.contentId = ra.contentId;
    row.isInline = ra.inlineDisp;
    detail.attachments.append(row);
    attData.append(ra.data);
  }
  const QByteArray rebuilt = EmlWriter::build(detail, attData);
  const RawMail rm = eml::Parser::parse(rebuilt, QStringLiteral("rebuilt.eml"));
  CHECK(rm.subject == m.subject);
  CHECK(rm.fromName == m.fromName);
  CHECK(rm.fromAddr == m.fromAddr);
  CHECK(rm.bodyHtml.contains(QStringLiteral("Setup 위반")));
  CHECK(rm.bodyText.contains(QStringLiteral("Setup 위반")));
  CHECK(rm.attachments.size() == 5);
  QStringList names;
  for (const RawAttachment& ra : rm.attachments) {
    names.append(ra.name);
  }
  names.sort();
  CHECK(names.contains(QStringLiteral("timing_log.txt")));
  CHECK(names.contains(QStringLiteral("report.pdf")));
  CHECK(names.contains(QStringLiteral("notes.v")));

  // Utilities.
  CHECK(textutil::normalizeSubject(QStringLiteral("RE: [공지] 주간 보고")) ==
        QStringLiteral("주간 보고"));
  CHECK(textutil::htmlToPlainText(QStringLiteral("<p>a &amp; b</p><p>c</p>")) ==
        QStringLiteral("a & b\nc"));
  CHECK(sha256util::sha256Hex("abc") ==
        QStringLiteral("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff"
                       "61f20015ad"));
  runEmlCharsetTests();
  return finishTest("sol_eml_tests");
}
