#include <QApplication>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QTemporaryDir>

#include "Check.h"
#include "FakePstReadPort.h"
#include "core/MailDatabase.h"
#include "ui/PstImportDialog.h"

namespace {

QString writePst(const QString& dir, const QByteArray& body,
                 const QString& name = QStringLiteral("Old.pst")) {
  QDir().mkpath(dir);
  QFile f(QDir(dir).filePath(name));
  if (!f.open(QIODevice::WriteOnly)) {
    return QString();
  }
  f.write(body);
  f.close();
  return f.fileName();
}

}  // namespace

int runPstImportUiChecks() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString dataDir = tmp.path() + "/data";
  QDir().mkpath(dataDir);
  const QByteArray body(1024, 'P');
  {
    const QString pst = writePst(tmp.path() + "/in", body);
    auto fake = std::make_shared<FakePstReadPort>();
    fake->folders.insert(QStringLiteral("받은편지함"),
                         {fakeRef(QStringLiteral("u1"), QStringLiteral("U1")),
                          fakeRef(QStringLiteral("u2"), QStringLiteral("U2"))});
    PstImportDialog dlg(dataDir,
                        [fake]() -> std::unique_ptr<pstimport::PstReadPort> {
                          auto copy = std::make_unique<FakePstReadPort>();
                          copy->folders = fake->folders;
                          return copy;
                        });
    dlg.setPstPath(pst);
    CHECK(dlg.pstPath() == pst);
    CHECK(!dlg.running() && !dlg.cancelButton()->isEnabled());
    dlg.startImport();
    CHECK(dlg.running());
    CHECK(!dlg.startButton()->isEnabled());
    CHECK(dlg.cancelButton()->isEnabled());
    CHECK(waitUntil([&dlg]() { return !dlg.running(); }, 8000));
    pump(60);
    CHECK(dlg.lastReport().ok);
    CHECK(dlg.lastReport().imported == 2);
    CHECK(dlg.statusLabel()->text().contains(QStringLiteral("완료")));
    CHECK(dlg.errorLabel()->text().isEmpty());
    CHECK(dlg.progressBar()->value() == 100);
    // The dialog imported into the app's real DB, so the sidebar can list it.
    MailDatabase db;
    QString err;
    CHECK(db.open(QDir(dataDir).filePath(QStringLiteral("sol-mail.db")),
                  &err));
    CHECK(db.countMails() == 2);
    CHECK(db.folderCounts().value(QStringLiteral("PST/Old/받은편지함")) == 2);
    db.close();
  }
  // Missing file: three-tier error, no worker thread started.
  {
    PstImportDialog dlg(dataDir);
    dlg.setPstPath(tmp.path() + "/missing.pst");
    dlg.startImport();
    CHECK(!dlg.running());
    CHECK(dlg.errorLabel()->text().contains(QStringLiteral("①")));
    CHECK(dlg.errorLabel()->text().contains(QStringLiteral("찾을 수 없습니다")));
  }
  // Classic Outlook not available (default port on Linux/macOS, or stub):
  // the failure surfaces as the ①/②/③ guidance the user can act on.
  {
    const QString pst = writePst(tmp.path() + "/in", body,
                                 QStringLiteral("NoOutlook.pst"));
    PstImportDialog dlg(dataDir);
    dlg.setPstPath(pst);
    dlg.startImport();
    CHECK(waitUntil([&dlg]() { return !dlg.running(); }, 8000));
    pump(40);
    CHECK(!dlg.lastReport().ok);
    CHECK(dlg.errorLabel()->text().contains(QStringLiteral("③")));
  }
  // Partial import (one mail failed, folder list cut short): the summary
  // says 부분 완료 and the warning label keeps the count and reason.
  {
    const QString pst = writePst(tmp.path() + "/in", body,
                                 QStringLiteral("Partial.pst"));
    PstImportDialog dlg(
        dataDir, []() -> std::unique_ptr<pstimport::PstReadPort> {
          auto port = std::make_unique<FakePstReadPort>();
          port->truncatedResult = true;
          port->folders.insert(
              QStringLiteral("받은편지함"),
              {fakeRef(QStringLiteral("p1"), QStringLiteral("P1")),
               fakeRef(QStringLiteral("p2"), QStringLiteral("P2"))});
          port->readMailHook = [](const pstimport::MailRef& r) {
            if (r.entryId != QStringLiteral("p1")) {
              return pstbackup::Error();
            }
            return pstbackup::makeIoError(
                QStringLiteral("PST 첨부 파일을 추출하지 못했습니다"));
          };
          return port;
        });
    dlg.setPstPath(pst);
    dlg.startImport();
    CHECK(waitUntil([&dlg]() { return !dlg.running(); }, 8000));
    pump(60);
    CHECK(dlg.lastReport().ok);
    CHECK(dlg.lastReport().partial());
    CHECK(dlg.lastReport().imported == 1);
    CHECK(dlg.lastReport().failed == 1);
    CHECK(dlg.statusLabel()->text().contains(QStringLiteral("부분 완료")));
    CHECK(dlg.statusLabel()->text().contains(QStringLiteral("실패 1통")));
    CHECK(dlg.errorLabel()->text().contains(QStringLiteral("4000")));
    CHECK(dlg.errorLabel()->text().contains(QStringLiteral("첨부 파일")));
  }
  return g_failures;
}
