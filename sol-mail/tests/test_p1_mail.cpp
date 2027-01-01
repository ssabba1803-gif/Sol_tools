#include <QApplication>
#include <QBuffer>
#include <QColor>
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

bool isTransparent1x1(const QVariant& v) {
  if (!v.isValid()) {
    return false;
  }
  const QImage im = qvariant_cast<QImage>(v);
  return !im.isNull() && im.width() == 1 && im.height() == 1 &&
         qAlpha(im.pixel(0, 0)) == 0;
}

void browserResourceCases() {
  ProbeBrowser br;
  br.setCidFiles({{QStringLiteral("c1"), QStringLiteral("/nope.png")}});
  QImage px(2, 2, QImage::Format_RGB32);
  px.fill(Qt::red);
  br.setRemoteImages({{QStringLiteral("https://ok/img.png"), px}});
  const int img = int(QTextDocument::ImageResource);
  // Denied resources always carry a valid 1x1 transparent image (never an
  // invalid QVariant that would let QTextDocument read the file itself).
  CHECK(isTransparent1x1(br.loadResource(img, QUrl("file:///etc/passwd"))));
  CHECK(isTransparent1x1(br.loadResource(img, QUrl("qrc:/x.png"))));
  CHECK(isTransparent1x1(br.loadResource(img, QUrl("https://evil/x.png"))));
  CHECK(br.loadResource(img, QUrl("https://ok/img.png"))
            .isValid());
  CHECK(isTransparent1x1(br.loadResource(img, QUrl("cid:c1"))));
  QByteArray png;
  QBuffer buf(&png);
  CHECK(buf.open(QIODevice::WriteOnly));
  CHECK(px.save(&buf, "PNG"));
  const QUrl dataUrl(QStringLiteral("data:image/png;base64,") +
                     QString::fromLatin1(png.toBase64()));
  CHECK(br.loadResource(img, dataUrl).isValid());
  const QVariant htmlRes = br.loadResource(int(QTextDocument::HtmlResource),
                                           QUrl("file:///etc/passwd"));
  CHECK(htmlRes.isValid() && htmlRes.toString().isEmpty());
  const QVariant cssRes = br.loadResource(
      int(QTextDocument::StyleSheetResource), QUrl("file:///etc/passwd"));
  CHECK(cssRes.isValid() && cssRes.toString().isEmpty());
  const QVariant userRes = br.loadResource(int(QTextDocument::UserResource),
                                           QUrl("file:///etc/passwd"));
  CHECK(userRes.isValid());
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
