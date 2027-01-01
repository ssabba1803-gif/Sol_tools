#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "Check.h"
#include "FakePstReadPort.h"

#include "core/AttachmentStore.h"
#include "core/MailDatabase.h"
#include "core/PstAttachCount.h"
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

int runPstImportAttachCountChecks() {
  // SOL-001: a failed Attachments.Count query is not a real 0.
  using pstimport::AttachCountAction;
  CHECK(pstimport::classifyAttachCount(false, 0) == AttachCountAction::Fail);
  CHECK(pstimport::classifyAttachCount(false, 5) == AttachCountAction::Fail);
  CHECK(pstimport::classifyAttachCount(true, -1) == AttachCountAction::Fail);
  CHECK(pstimport::classifyAttachCount(true, 0) == AttachCountAction::Skip);
  CHECK(pstimport::classifyAttachCount(true, 1) == AttachCountAction::Read);
  CHECK(pstimport::classifyAttachCount(true, 9) == AttachCountAction::Read);

  // When Outlook cannot answer the count, readPstAttachments returns an
  // error: the mail is not saved, no source key is recorded, and the next
  // import of the same .pst retries it instead of skipping it.
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  MailDatabase db;
  QString err;
  CHECK(db.open(tmp.path() + "/mail.db", &err));
  AttachmentStore store(tmp.path() + "/attachments");
  const QString pst = writePst(tmp.path() + "/in", QByteArray(2048, 'P'),
                               QStringLiteral("Count.pst"));
  CHECK(!pst.isEmpty());
  auto fake = std::make_shared<FakePstReadPort>();
  fake->folders.insert(
      QStringLiteral("받은편지함"),
      {fakeRef(QStringLiteral("cnt1"), QStringLiteral("첨부 개수 실패"))});
  fake->readMailHook = [](const pstimport::MailRef&) {
    return pstbackup::makeIoError(
        QStringLiteral("PST 첨부 파일을 추출하지 못했습니다"));
  };
  const pstimport::Report rep = runImport(db, store, pst, fake);
  CHECK(rep.ok);
  CHECK(rep.imported == 0 && rep.failed == 1 && rep.skipped == 0);
  CHECK(rep.partial());
  CHECK(db.countMails() == 0);
  CHECK(!db.hasSourceKey(pstimport::pstSourceKey(pst, QStringLiteral("cnt1"))));

  auto retry = std::make_shared<FakePstReadPort>();
  retry->folders = fake->folders;
  const pstimport::Report rep2 = runImport(db, store, pst, retry);
  CHECK(rep2.ok && !rep2.partial());
  CHECK(rep2.imported == 1 && rep2.skipped == 0 && rep2.failed == 0);
  CHECK(db.hasSourceKey(pstimport::pstSourceKey(pst, QStringLiteral("cnt1"))));
  CHECK(db.countMails() == 1);

  // A mail with a real Count of 0 attachments still succeeds and records its
  // source key (only failed count queries are treated as failures).
  auto zero = std::make_shared<FakePstReadPort>();
  zero->folders.insert(
      QStringLiteral("받은편지함"),
      {fakeRef(QStringLiteral("zero1"), QStringLiteral("첨부 없음"))});
  const pstimport::Report rep3 = runImport(db, store, pst, zero);
  CHECK(rep3.ok && !rep3.partial());
  CHECK(rep3.imported == 1 && rep3.failed == 0 && rep3.skipped == 0);
  CHECK(db.hasSourceKey(pstimport::pstSourceKey(pst, QStringLiteral("zero1"))));
  CHECK(db.countMails() == 2);
  db.close();
  return g_failures;
}
