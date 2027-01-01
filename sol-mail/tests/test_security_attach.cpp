#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include "Check.h"
#include "core/AttachmentKinds.h"
#include "core/AttachmentPolicy.h"

namespace {

bool writeRaw(const QString& path, const QByteArray& data) {
  QDir().mkpath(QFileInfo(path).absolutePath());
  QFile f(path);
  if (!f.open(QIODevice::WriteOnly)) {
    return false;
  }
  return f.write(data) == data.size();
}

AttachmentRow row(const QString& name, const QString& mime,
                  const QString& rel) {
  AttachmentRow a;
  a.name = name;
  a.mime = mime;
  a.relPath = rel;
  a.sha256 = QString(64, QLatin1Char('b'));
  a.sizeBytes = 8;
  return a;
}

void policyCases() {
  const QString pdfMime = QStringLiteral("application/pdf");
  const QStringList blocked = {
      "x.url", "x.chm", "x.iso", "x.vhd", "x.vhdx", "x.msc", "x.scf",
      "x.img", "x.lnk", "x.ps1", "x.bat", "x.cmd", "x.vbs", "x.js",
      "x.hta", "x.scr", "x.reg", "x.msi", "x.exe", "x.com", "x.pif",
      "x.gadget", "x.jar", "x.appref-ms", "x.cpl", "x.inf", "x.xll",
      "x.docm", "x.xlsm", "x.pptm", "invoice.pdf.exe"};
  for (const QString& n : blocked) {
    CHECK(!attachmentOpenAllowed(n, pdfMime));
    CHECK(attachmentOpenDecision(n, pdfMime) == OpenDecision::Block);
    CHECK(attachKind(n, pdfMime) == AttachKind::Other);
  }
  const QStringList confirm = {"a.doc", "a.docx", "a.xls", "a.xlsx",
                               "a.ppt", "a.pptx", "a.zip"};
  for (const QString& n : confirm) {
    CHECK(attachmentOpenAllowed(n, QString()));
    CHECK(attachmentOpenNeedsConfirm(n));
    CHECK(attachmentOpenDecision(n, QString()) == OpenDecision::Confirm);
  }
  const QStringList plain = {"a.pdf", "a.txt", "a.png", "a.hwp"};
  for (const QString& n : plain) {
    CHECK(attachmentOpenDecision(n, pdfMime) == OpenDecision::Allow);
  }
  CHECK(attachKind(QStringLiteral("photo.png"),
                   QStringLiteral("application/octet-stream")) ==
        AttachKind::Image);
  CHECK(attachKind(QStringLiteral("x.url"), pdfMime) == AttachKind::Other);
  CHECK(attachmentOpenAllowed(QStringLiteral("doc.pdf"), pdfMime));
}

void prepareBlockedCases() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString root = tmp.path() + "/att";
  CHECK(writeRaw(root + "/2026/x.url", "[InternetShortcut]\nURL=http://x\n"));
  AttachmentRow a = row(QStringLiteral("x.url"),
                        QStringLiteral("application/pdf"),
                        QStringLiteral("2026/x.url"));
  QString out;
  QString err;
  CHECK(!prepareAttachmentOpen(root, a, &out, &err));
  CHECK(err.contains(QStringLiteral("차단")));
  a.name = QStringLiteral("x.chm");
  CHECK(!prepareAttachmentOpen(root, a, &out, &err));
  CHECK(err.contains(QStringLiteral("차단")));
}

}  // namespace

int runSecurityAttachChecks() {
  policyCases();
  prepareBlockedCases();
  return g_failures;
}
