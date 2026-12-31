#include <QApplication>
#include <QBuffer>
#include <QFile>
#include <QTemporaryDir>
#include <QTextDocument>

#include "Check.h"
#include "core/AppPaths.h"
#include "core/AppSettings.h"
#include "core/AttachmentPolicy.h"
#include "ui/MailTextBrowser.h"

namespace {
struct ProbeBrowser : MailTextBrowser {
  using MailTextBrowser::loadResource;
};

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
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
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
  QString out;
  QString err;
  CHECK(prepareAttachmentOpen(root, row, &out, &err));
  CHECK(!out.isEmpty() && QFile::exists(out));
  row.name = QStringLiteral("doc.pdf.exe");
  CHECK(!prepareAttachmentOpen(root, row, &out, &err));
  CHECK(err.contains(QStringLiteral("차단")));
  row.name = QStringLiteral("doc.pdf");
  row.compressed = true;
  CHECK(!prepareAttachmentOpen(root, row, &out, &err));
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
  CHECK(!br.loadResource(img, QUrl(QStringLiteral("qrc:/x.png"))).isValid());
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
                         QUrl(QStringLiteral("file:///etc/passwd")))
             .isValid());
}
}  // namespace

int runP1SettingsChecks();

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  attachmentPolicyCases();
  browserResourceCases();
  runP1SettingsChecks();
  return finishTest("sol_p1_mail_tests");
}
