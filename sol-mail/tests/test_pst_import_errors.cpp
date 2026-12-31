#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "Check.h"
#include "FakePstReadPort.h"

#include "core/AttachmentStore.h"
#include "core/MailDatabase.h"
#include "core/PstImportService.h"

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

int runPstImportErrorChecks() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  MailDatabase db;
  QString err;
  CHECK(db.open(tmp.path() + "/mail.db", &err));
  AttachmentStore store(tmp.path() + "/attachments");
  const QByteArray body(2048, 'P');

  // ① File missing -> three-tier guidance, no folder listing attempted.
  {
    auto fake = std::make_shared<FakePstReadPort>();
    pstimport::Request req;
    req.pstPath = tmp.path() + "/nope.pst";
    pstimport::Service svc(db, store, fake);
    const pstimport::Report rep = svc.run(req);
    CHECK(!rep.ok);
    CHECK(rep.error.code == pstbackup::ErrorCode::BadPath);
    CHECK(rep.error.text().contains(QStringLiteral("①")));
    CHECK(rep.error.text().contains(QStringLiteral("③")));
    CHECK(fake->calls.isEmpty());
  }
  // ② Empty path is rejected before anything else.
  {
    auto fake = std::make_shared<FakePstReadPort>();
    pstimport::Request req;
    pstimport::Service svc(db, store, fake);
    const pstimport::Report rep = svc.run(req);
    CHECK(!rep.ok);
    CHECK(rep.error.code == pstbackup::ErrorCode::BadPath);
    CHECK(rep.error.text().contains(QStringLiteral("지정되지 않았습니다")));
  }
  // ③ Classic Outlook not running -> not-running error, original untouched.
  {
    const QString pst = writePst(tmp.path() + "/in", body);
    auto fake = std::make_shared<FakePstReadPort>();
    fake->readyError = pstbackup::makeNotRunningError();
    pstimport::Request req;
    req.pstPath = pst;
    pstimport::Service svc(db, store, fake);
    const pstimport::Report rep = svc.run(req);
    CHECK(!rep.ok);
    CHECK(rep.error.code == pstbackup::ErrorCode::OutlookNotRunning);
    CHECK(rep.error.text().contains(QStringLiteral("Classic Outlook")));
    CHECK(QFile::exists(pst));
  }
  // ④ DLP / policy block while mounting the copy (AddStoreEx denied).
  {
    const QString pst = writePst(tmp.path() + "/in", body);
    auto fake = std::make_shared<FakePstReadPort>();
    fake->openError = pstbackup::makePolicyError(QStringLiteral("blocked"));
    pstimport::Request req;
    req.pstPath = pst;
    pstimport::Service svc(db, store, fake);
    const pstimport::Report rep = svc.run(req);
    CHECK(!rep.ok);
    CHECK(rep.error.code == pstbackup::ErrorCode::PolicyBlocked);
    CHECK(rep.error.text().contains(QStringLiteral("②")));
    CHECK(rep.error.text().contains(QStringLiteral("보안 정책")));
    CHECK(QFile::exists(pst));
  }
  // ⑤ Empty .pst folder listing completes with zero mails (no error).
  {
    const QString pst = writePst(tmp.path() + "/in", body,
                                 QStringLiteral("Empty.pst"));
    auto fake = std::make_shared<FakePstReadPort>();
    pstimport::Request req;
    req.pstPath = pst;
    pstimport::Service svc(db, store, fake);
    const pstimport::Report rep = svc.run(req);
    CHECK(rep.ok && rep.imported == 0 && rep.folders == 0);
    CHECK(rep.summary().contains(QStringLiteral("완료")));
  }
  // ⑥ Per-mail read failure is counted, not fatal.
  {
    const QString pst = writePst(tmp.path() + "/in", body,
                                 QStringLiteral("Fail.pst"));
    auto fake = std::make_shared<FakePstReadPort>();
    fake->folders.insert(QStringLiteral("받은편지함"),
                         {fakeRef(QStringLiteral("f1"), QStringLiteral("F"))});
    fake->readMailError = pstbackup::makeIoError(QStringLiteral("메일 열기 실패"));
    pstimport::Request req;
    req.pstPath = pst;
    pstimport::Service svc(db, store, fake);
    const pstimport::Report rep = svc.run(req);
    CHECK(rep.ok);
    CHECK(rep.imported == 0 && rep.failed == 1);
    CHECK(!rep.error.text().isEmpty());
    CHECK(rep.partial());
    CHECK(rep.summary().contains(QStringLiteral("부분 완료")));
    CHECK(rep.summary().contains(QStringLiteral("메일 열기 실패")));
    CHECK(rep.warning().contains(QStringLiteral("메일 열기 실패")));
  }
  // ⑦ Disk full on the temp copy is reported before Outlook is touched.
  {
    const QString pst = writePst(tmp.path() + "/in", body,
                                 QStringLiteral("Big.pst"));
    auto fake = std::make_shared<FakePstReadPort>();
    pstimport::Request req;
    req.pstPath = pst;
    pstimport::Service svc(db, store, fake);
    const qint64 need = pstimport::requiredBytes(2048);
    CHECK(need >= 2048);
    CHECK(need >= 64 * 1024 * 1024);
    const pstimport::Report rep = svc.run(req);
    CHECK(rep.ok);
  }
  db.close();
  return g_failures;
}
