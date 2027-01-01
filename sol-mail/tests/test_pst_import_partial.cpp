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
                 const QString& name) {
  QDir().mkpath(dir);
  QFile f(QDir(dir).filePath(name));
  if (!f.open(QIODevice::WriteOnly)) {
    return QString();
  }
  f.write(body);
  f.close();
  return f.fileName();
}

pstimport::Report runImport(MailDatabase& db, AttachmentStore& store,
                            const QString& pst,
                            std::shared_ptr<FakePstReadPort> fake) {
  pstimport::Request req;
  req.pstPath = pst;
  pstimport::Service svc(db, store, fake);
  return svc.run(req);
}

}  // namespace

int runPstImportPartialChecks() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  MailDatabase db;
  QString err;
  CHECK(db.open(tmp.path() + "/mail.db", &err));
  AttachmentStore store(tmp.path() + "/attachments");
  const QByteArray body(2048, 'P');

  // A mail whose attachment extraction fails is a partial failure (count and
  // reason in the report), is NOT saved or recorded as imported, and the next
  // import of the same .pst retries it.
  {
    const QString pst =
        writePst(tmp.path() + "/in", body, QStringLiteral("Attach.pst"));
    auto fake = std::make_shared<FakePstReadPort>();
    fake->storeIdValue = QStringLiteral("store-attach-1");
    fake->folders.insert(
        QStringLiteral("받은편지함"),
        {fakeRef(QStringLiteral("a1"), QStringLiteral("첨부 실패 메일")),
         fakeRef(QStringLiteral("a2"), QStringLiteral("정상 메일"))});
    fake->readMailHook = [](const pstimport::MailRef& ref) {
      if (ref.entryId != QStringLiteral("a1")) {
        return pstbackup::Error();
      }
      return pstbackup::makeIoError(
          QStringLiteral("PST 첨부 파일을 추출하지 못했습니다"));
    };
    const pstimport::Report rep = runImport(db, store, pst, fake);
    CHECK(rep.ok);
    CHECK(rep.partial());
    CHECK(rep.imported == 1 && rep.failed == 1 && rep.skipped == 0);
    CHECK(rep.summary().contains(QStringLiteral("부분 완료")));
    CHECK(rep.summary().contains(QStringLiteral("실패 1통")));
    CHECK(rep.summary().contains(QStringLiteral("첨부 파일을 추출")));
    CHECK(rep.warning().contains(QStringLiteral("다시 시도")));
    CHECK(rep.warning().contains(QStringLiteral("첨부 파일을 추출")));
    // The failed mail was not stored, so it is not skipped next time.
    CHECK(db.countMails() == 1);
    CHECK(!db.hasSourceKey(pstimport::pstSourceKey(
        pst, QStringLiteral("a1"))));
    CHECK(db.hasSourceKey(pstimport::pstSourceKey(
        pst, QStringLiteral("a2"))));
    // The StoreID from openStore reaches every read call.
    CHECK(fake->listedStoreId == QStringLiteral("store-attach-1"));
    CHECK(fake->readMailsStoreId == QStringLiteral("store-attach-1"));
    CHECK(fake->readMailStoreId == QStringLiteral("store-attach-1"));

    auto retry = std::make_shared<FakePstReadPort>();
    retry->folders = fake->folders;
    const pstimport::Report rep2 = runImport(db, store, pst, retry);
    CHECK(rep2.ok && !rep2.partial());
    CHECK(rep2.imported == 1 && rep2.skipped == 1 && rep2.failed == 0);
    CHECK(rep2.summary().contains(QStringLiteral("완료")));
    CHECK(!rep2.summary().contains(QStringLiteral("부분")));
    CHECK(rep2.warning().isEmpty());
    CHECK(db.hasSourceKey(pstimport::pstSourceKey(
        pst, QStringLiteral("a1"))));
    CHECK(db.countMails() == 2);
  }

  // Folder listing cut short by the folder cap: the report carries
  // `truncated`, the summary says 부분 완료 and the warning explains it.
  {
    const QString pst =
        writePst(tmp.path() + "/in", body, QStringLiteral("Cut.pst"));
    auto fake = std::make_shared<FakePstReadPort>();
    fake->truncatedResult = true;
    fake->folders.insert(QStringLiteral("받은편지함"),
                         {fakeRef(QStringLiteral("t1"), QStringLiteral("T"))});
    const pstimport::Report rep = runImport(db, store, pst, fake);
    CHECK(rep.ok);
    CHECK(rep.truncated);
    CHECK(rep.partial());
    CHECK(rep.imported == 1 && rep.failed == 0);
    CHECK(rep.summary().contains(QStringLiteral("부분 완료")));
    CHECK(rep.summary().contains(QStringLiteral("4000")));
    CHECK(rep.warning().contains(QStringLiteral("4000")));
    CHECK(rep.warning().contains(QStringLiteral("폴더")));
    CHECK(rep.warning().contains(QStringLiteral(".pst")));
  }
  db.close();
  return g_failures;
}
