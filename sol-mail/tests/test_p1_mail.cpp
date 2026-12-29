#include <QBuffer>
#include <QApplication>
#include <QFile>
#include <QImage>
#include <QTemporaryDir>
#include <QTextDocument>

#include "Check.h"
#include "core/AppPaths.h"
#include "core/AppSettings.h"
#include "core/AttachmentPolicy.h"
#include "core/CredentialStore.h"
#include "core/ImapSource.h"
#include "ui/MailTextBrowser.h"

namespace {
struct ProbeBrowser : MailTextBrowser {
  using MailTextBrowser::loadResource;
};
void imapSecurityCases() {
  bool ok = false;
  CHECK(parseImapSecurity(QStringLiteral("SSL"), &ok) ==
        ImapSecurity::Ssl && ok);
  CHECK(parseImapSecurity(QStringLiteral("starttls"), &ok) ==
        ImapSecurity::StartTls && ok);
  CHECK(parseImapSecurity(QStringLiteral("none"), &ok) ==
        ImapSecurity::PlainLocal && ok);
  CHECK(parseImapSecurity(QStringLiteral("없음"), &ok) ==
        ImapSecurity::PlainLocal && ok);
  CHECK(parseImapSecurity(QStringLiteral("tls"), &ok) ==
        ImapSecurity::Ssl && !ok);
  CHECK(parseImapSecurity(QString(), &ok) == ImapSecurity::Ssl && !ok);
  CHECK(imapPlainHostAllowed(QStringLiteral("localhost")));
  CHECK(imapPlainHostAllowed(QStringLiteral("127.0.0.1")));
  CHECK(imapPlainHostAllowed(QStringLiteral("::1")));
  CHECK(!imapPlainHostAllowed(QStringLiteral("10.0.0.5")));
  const QString k1 = imapLockKey(QStringLiteral("Mail.Corp.COM"),
                                 QStringLiteral("Me@X"));
  const QString k2 = imapLockKey(QStringLiteral("mail.corp.com"),
                                 QStringLiteral("me@x"));
  CHECK(k1 == k2);
  MemoryCredentialStore creds; QString err;
  ImapSource remote(QStringLiteral("10.0.0.5"), 143, QStringLiteral("none"),
                    QStringLiteral("me"), &creds);
  CHECK(remote.setPassword(QStringLiteral("pw"), &err));
  CHECK(!remote.testConnection(&err));
  CHECK(err.contains(QStringLiteral("보안 모드")));
  CHECK(remote.authAttemptCount() == 0);
  ImapSource unknown(QStringLiteral("127.0.0.1"), 143,
                     QStringLiteral("bogus"), QStringLiteral("me"), &creds);
  CHECK(!unknown.testConnection(&err));
  CHECK(unknown.authAttemptCount() == 0);
}
void attachmentPolicyCases() {
  CHECK(isExecutableAttachment(QStringLiteral("setup.exe")));
  CHECK(isExecutableAttachment(QStringLiteral("invoice.pdf.exe")));
  CHECK(isExecutableAttachment(QStringLiteral("run.BAT.")));
  CHECK(isExecutableAttachment(QStringLiteral("script.ps1")));
  CHECK(!isExecutableAttachment(QStringLiteral("report.pdf")));
  CHECK(!isExecutableAttachment(QStringLiteral("notes.txt ")));
  CHECK(attachmentOpenAllowed(QStringLiteral("a.pdf"),
                              QStringLiteral("application/pdf")));
  CHECK(!attachmentOpenAllowed(QStringLiteral("a.exe"),
                               QStringLiteral("image/png")));
  CHECK(!attachmentOpenAllowed(QStringLiteral("data.bin"),
                               QStringLiteral("application/octet-stream")));
  const QString sha = QString(64, QLatin1Char('a'));
  const QString longName = QString(120, QLatin1Char('x')) + "/../evil.txt";
  const QString safe = safeAttachmentFileName(longName, sha);
  CHECK(safe.endsWith(QStringLiteral(".txt")));
  CHECK(safe.size() <= 12 + 1 + 48 + 4);
  QTemporaryDir tmp; CHECK(tmp.isValid());
  const QString root = tmp.path();
  QDir().mkpath(root + "/2026/12");
  QFile f(root + "/2026/12/doc.pdf");
  CHECK(f.open(QIODevice::WriteOnly));
  f.write("%PDF-1.4 test");
  f.close();
  AttachmentRow row;
  row.sha256 = sha;
  row.name = QStringLiteral("doc.pdf");
  row.mime = QStringLiteral("application/pdf");
  row.relPath = QStringLiteral("2026/12/doc.pdf");
  QString out; QString err;
  CHECK(prepareAttachmentOpen(root, row, &out, &err));
  CHECK(!out.isEmpty() && QFile::exists(out));
  row.name = QStringLiteral("doc.pdf.exe");
  CHECK(!prepareAttachmentOpen(root, row, &out, &err));
  CHECK(err.contains(QStringLiteral("차단")));
  row.name = QStringLiteral("doc.pdf");
  row.compressed = true;
  CHECK(!prepareAttachmentOpen(root, row, &out, &err));
}
void settingsKeyCases() {
  QTemporaryDir tmp; CHECK(tmp.isValid());
  const QString ini = tmp.filePath(QStringLiteral("settings.ini"));
  QFile f(ini);
  CHECK(f.open(QIODevice::WriteOnly));
  f.write("[llm]\napiKey=sk-LEGACY\nbaseUrl=http://x/v1\n");
  f.close();
  const AppSettings a = AppSettings::load(ini);
  CHECK(a.apiKey == QStringLiteral("sk-LEGACY"));
  QFile g(ini);
  CHECK(g.open(QIODevice::ReadOnly));
  CHECK(!g.readAll().contains("sk-LEGACY"));
  g.close();
  AppSettings b = a;
  b.apiKey = QStringLiteral("sk-NEW-KEY");
  CHECK(b.save(ini));
  QFile h(ini);
  CHECK(h.open(QIODevice::ReadOnly));
  CHECK(!h.readAll().contains("sk-NEW-KEY"));
  h.close();
  CHECK(AppSettings::load(ini).apiKey == QStringLiteral("sk-NEW-KEY"));
}
void browserResourceCases() {
  ProbeBrowser br;
  br.setCidFiles({{QStringLiteral("c1"), QStringLiteral("/nope.png")}});
  QImage px(2, 2, QImage::Format_RGB32);
  px.fill(Qt::red);
  br.setRemoteImages({{QStringLiteral("https://ok/img.png"), px}});
  const int img = int(QTextDocument::ImageResource);
  CHECK(!br.loadResource(img, QUrl(QStringLiteral("file:///etc/passwd")))
             .isValid());
  CHECK(!br.loadResource(img, QUrl(QStringLiteral("qrc:/x.png")))
             .isValid());
  CHECK(!br.loadResource(img, QUrl(QStringLiteral("https://evil/x.png")))
             .isValid());
  CHECK(br.loadResource(img, QUrl(QStringLiteral("https://ok/img.png")))
            .isValid());
  CHECK(!br.loadResource(img, QUrl(QStringLiteral("cid:c1"))).isValid());
  QByteArray png;
  QBuffer buf(&png);
  CHECK(buf.open(QIODevice::WriteOnly));
  CHECK(px.save(&buf, "PNG"));
  const QUrl dataUrl(QStringLiteral("data:image/png;base64,") +
                     QString::fromLatin1(png.toBase64()));
  CHECK(br.loadResource(img, dataUrl).isValid());
  CHECK(!br.loadResource(int(QTextDocument::HtmlResource),
                         QUrl(QStringLiteral("file:///etc/passwd"))).isValid());
}
}  // namespace
int main(int argc, char** argv) {
  QApplication app(argc, argv);
  imapSecurityCases();
  attachmentPolicyCases();
  settingsKeyCases();
  browserResourceCases();
  return finishTest("sol_p1_mail_tests");
}
