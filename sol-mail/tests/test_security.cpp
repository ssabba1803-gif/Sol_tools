#include <QApplication>
#include <QColor>
#include <QFile>
#include <QImage>
#include <QTemporaryDir>
#include <QTextDocument>

#include "Check.h"
#include "core/HtmlImageFilter.h"
#include "ui/MailTextBrowser.h"

namespace {

struct ProbeBrowser : MailTextBrowser {
  using MailTextBrowser::loadResource;
};

bool isTransparent1x1(const QVariant& v) {
  if (!v.isValid()) {
    return false;
  }
  const QImage im = qvariant_cast<QImage>(v);
  return !im.isNull() && im.width() == 1 && im.height() == 1 &&
         qAlpha(im.pixel(0, 0)) == 0;
}

bool isRedImage(const QVariant& v) {
  if (!v.isValid()) {
    return false;
  }
  const QImage im = qvariant_cast<QImage>(v);
  return !im.isNull() && im.width() == 4 && im.height() == 4;
}

bool isOkImage(const QVariant& v) {
  if (!v.isValid()) {
    return false;
  }
  const QImage im = qvariant_cast<QImage>(v);
  return !im.isNull() && im.width() == 2 && im.height() == 2;
}

QString pngPath(const QTemporaryDir& tmp, const QString& name) {
  QImage img(4, 4, QImage::Format_ARGB32);
  img.fill(QColor(255, 0, 0));
  const QString path = tmp.path() + "/" + name;
  img.save(path, "PNG");
  return path;
}

void loadResourceDenyCases() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString secret = pngPath(tmp, QStringLiteral("secret.png"));
  ProbeBrowser br;
  br.setCidFiles({{QStringLiteral("c1"), secret}});
  QImage ok(2, 2, QImage::Format_RGB32);
  ok.fill(Qt::red);
  br.setRemoteImages({{QStringLiteral("https://ok/img.png"), ok}});
  const int img = int(QTextDocument::ImageResource);
  const QStringList denied = {
      QUrl::fromLocalFile(secret).toString(),
      QStringLiteral("file:///etc/passwd"),
      QStringLiteral("C:/secret.png"),
      QStringLiteral("\\\\127.0.0.1\\share\\x.png"),
      QStringLiteral("//127.0.0.1/share/x.png"),
      QStringLiteral("secret.png"),
      QStringLiteral("https://evil.example/x.png"),
      QStringLiteral("http://127.0.0.1:8080/x.png"),
      QStringLiteral("data:image/png;base64,@@@notbase64"),
      QStringLiteral("data:text/html,<b>x</b>"),
      QStringLiteral("cid:missing")};
  for (const QString& u : denied) {
    CHECK(isTransparent1x1(br.loadResource(img, QUrl(u))));
  }
  // The registered cid file and the approved remote image still resolve.
  CHECK(isRedImage(br.loadResource(img, QUrl(QStringLiteral("cid:c1")))));
  CHECK(isOkImage(
      br.loadResource(img, QUrl(QStringLiteral("https://ok/img.png")))));
  // Non-image resources never return an invalid QVariant (file fallback).
  const QList<int> types = {int(QTextDocument::StyleSheetResource),
                            int(QTextDocument::HtmlResource),
                            int(QTextDocument::UserResource)};
  for (int t : types) {
    const QVariant v = br.loadResource(t, QUrl::fromLocalFile(secret));
    CHECK(v.isValid() && v.toString().isEmpty());
    const QVariant u = br.loadResource(
        t, QUrl(QStringLiteral("\\\\127.0.0.1\\share\\x.css")));
    CHECK(u.isValid() && u.toString().isEmpty());
  }
  // The document asks loadResource for the local file and only gets the
  // transparent pixel, never the red image on disk.
  const QString fileUrl = QUrl::fromLocalFile(secret).toString();
  br.setHtml(QStringLiteral("<img src=\"") + fileUrl + QStringLiteral("\">"));
  const QVariant docRes = br.document()->resource(
      QTextDocument::ImageResource, QUrl::fromLocalFile(secret));
  CHECK(docRes.isValid() && isTransparent1x1(docRes));
}

}  // namespace

int runSecurityFilterChecks();
int runSecurityAttachChecks();
int runSecurityUiChecks();
int runSecurityDbChecks();

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  loadResourceDenyCases();
  runSecurityFilterChecks();
  runSecurityAttachChecks();
  runSecurityUiChecks();
  runSecurityDbChecks();
  return finishTest("sol_security_tests");
}
