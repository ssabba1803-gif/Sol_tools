#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>

#include "Check.h"
#include "core/AttachmentPolicy.h"
#include "core/AttachmentSave.h"
#include "core/TextUtil.h"
#include "ui/AttachmentPanel.h"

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

void bidiCases() {
  const QString rlo = QString::fromUtf8("\xE2\x80\xAE");
  const QString lri = QString::fromUtf8("\xE2\x81\xA6");
  const QString raw = QStringLiteral("inv") + rlo + QStringLiteral("fdp") +
                      lri + QStringLiteral(".txt");
  const QString clean = textutil::stripBidiControls(raw);
  CHECK(clean == QStringLiteral("invfdp.txt"));
  CHECK(textutil::stripBidiControls(QStringLiteral("보고서 2026.pdf")) ==
        QStringLiteral("보고서 2026.pdf"));
  CHECK(textutil::sanitizeFileName(raw) == QStringLiteral("invfdp.txt"));
  const QString sha = QString(64, QLatin1Char('c'));
  const QString safe = safeAttachmentFileName(
      QStringLiteral("a") + rlo + QStringLiteral("b.txt"), sha);
  CHECK(!safe.contains(QChar(0x202E)));
  CHECK(safe.endsWith(QStringLiteral(".txt")));
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString path = attachsave::uniqueFilePath(
      tmp.path(), QStringLiteral("x") + rlo + QStringLiteral("y.txt"));
  CHECK(QFileInfo(path).fileName() == QStringLiteral("xy.txt"));
  // Bidi controls vanish from the chip label as well.
  AttachmentPanel panel;
  panel.setAttachments(
      {row(QStringLiteral("a") + rlo + QStringLiteral("b.txt"),
           QStringLiteral("text/plain"), QStringLiteral("2026/a.txt"))},
      tmp.path(), QString());
  CHECK(panel.chipCount() == 1);
  CHECK(!panel.chipAt(0)->text().contains(QChar(0x202E)));
  CHECK(!panel.chipAt(0)->toolTip().contains(QChar(0x202E)));
}

void panelCases() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString root = tmp.path() + "/att";
  CHECK(writeRaw(root + "/2026/brief.doc", "doc-bytes"));
  CHECK(writeRaw(root + "/2026/x.url", "[InternetShortcut]\n"));
  AttachmentPanel panel;
  panel.setAttachments(
      {row(QStringLiteral("brief.doc"), QStringLiteral("application/msword"),
           QStringLiteral("2026/brief.doc")),
       row(QStringLiteral("x.url"), QStringLiteral("application/pdf"),
           QStringLiteral("2026/x.url"))},
      root, QString());
  CHECK(panel.chipCount() == 2);
  int asked = 0;
  int opened = 0;
  QString askedName;
  QObject::connect(&panel, &AttachmentPanel::documentOpened,
                   [&opened](const QString&) { ++opened; });
  panel.setConfirmHook([&](const QString& name, const QString&) {
    ++asked;
    askedName = name;
    return false;
  });
  panel.show();
  pump(30);
  QPushButton* docChip = panel.chipForName(QStringLiteral("brief.doc"));
  CHECK(docChip != nullptr);
  if (docChip) {
    docChip->click();
    pump(20);
  }
  CHECK(asked == 1 && askedName == QStringLiteral("brief.doc"));
  CHECK(opened == 0);
  CHECK(panel.viewer()->toPlainText().contains(QStringLiteral("취소")));
  // A forged application/pdf .url is blocked before any confirmation.
  QPushButton* urlChip = panel.chipForName(QStringLiteral("x.url"));
  CHECK(urlChip != nullptr);
  if (urlChip) {
    urlChip->click();
    pump(20);
  }
  CHECK(asked == 1);
  CHECK(opened == 0);
  const QString msg = panel.viewer()->toPlainText();
  CHECK(msg.contains(QStringLiteral("차단")) ||
        msg.contains(QStringLiteral("열지 않습니다")));
}

}  // namespace

int runSecurityUiChecks() {
  bidiCases();
  panelCases();
  return g_failures;
}
