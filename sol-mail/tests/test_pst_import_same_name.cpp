#include <QDir>
#include <QFile>
#include <QFileInfo>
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

// Min HIGH: 서로 다른 경로의 같은 basename(Archive.pst) 두 개가 같은
// EntryID를 가져도 둘 다 가져와야 한다(sourceKey에 원본 PST 고유 id 결합).
int runPstImportSameNameChecks() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  MailDatabase db;
  QString err;
  CHECK(db.open(tmp.path() + "/mail.db", &err));
  AttachmentStore store(tmp.path() + "/attachments");
  const QString pstA = writePst(tmp.path() + "/one", QByteArray(2048, 'A'),
                                QStringLiteral("Archive.pst"));
  const QString pstB = writePst(tmp.path() + "/two", QByteArray(2048, 'B'),
                                QStringLiteral("Archive.pst"));
  CHECK(!pstA.isEmpty() && !pstB.isEmpty());
  CHECK(pstimport::pstSourceId(pstA) != pstimport::pstSourceId(pstB));
  CHECK(pstimport::pstSourceKey(pstA, QStringLiteral("e1")) !=
        pstimport::pstSourceKey(pstB, QStringLiteral("e1")));
  // Same path with different separators/.. segments maps to the same id.
  CHECK(pstimport::pstSourceKey(QFileInfo(pstA).absolutePath() +
                                    "/../one/" + QFileInfo(pstA).fileName(),
                                QStringLiteral("e1")) ==
        pstimport::pstSourceKey(pstA, QStringLiteral("e1")));

  auto fakeA = std::make_shared<FakePstReadPort>();
  fakeA->folders.insert(
      QStringLiteral("받은편지함"),
      {fakeRef(QStringLiteral("e1"), QStringLiteral("첫 PST 메일")),
       fakeRef(QStringLiteral("e2"), QStringLiteral("첫 PST 메일2"), 2000)});
  const pstimport::Report rA = runImport(db, store, pstA, fakeA);
  CHECK(rA.ok && rA.imported == 2 && rA.skipped == 0 && rA.failed == 0);
  CHECK(rA.stem == QStringLiteral("Archive"));

  // Different directory, same basename, same EntryIDs but other mails.
  auto fakeB = std::make_shared<FakePstReadPort>();
  fakeB->folders.insert(
      QStringLiteral("받은편지함"),
      {fakeRef(QStringLiteral("e1"), QStringLiteral("둘째 PST 메일"), 3000),
       fakeRef(QStringLiteral("e3"), QStringLiteral("둘째 PST 메일3"), 4000)});
  const pstimport::Report rB = runImport(db, store, pstB, fakeB);
  CHECK(rB.ok && rB.imported == 2 && rB.skipped == 0 && rB.failed == 0);
  CHECK(db.countMails() == 4);
  CHECK(db.hasSourceKey(pstimport::pstSourceKey(pstA, QStringLiteral("e1"))));
  CHECK(db.hasSourceKey(pstimport::pstSourceKey(pstB, QStringLiteral("e1"))));
  MailQuery q;
  q.limit = 50;
  CHECK(db.listMails(q).size() == 4);

  // Re-importing the first PST still skips its own two mails.
  auto againA = std::make_shared<FakePstReadPort>();
  againA->folders = fakeA->folders;
  const pstimport::Report rA2 = runImport(db, store, pstA, againA);
  CHECK(rA2.ok && rA2.imported == 0 && rA2.skipped == 2);
  CHECK(db.countMails() == 4);
  db.close();
  return g_failures;
}
