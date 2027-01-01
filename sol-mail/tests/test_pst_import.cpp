#include <QApplication>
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

// A tiny stand-in .pst so the read-only copy stage has real bytes to copy.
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

pstimport::Report runImport(MailDatabase& db, AttachmentStore& store,
                            const QString& pst,
                            std::shared_ptr<FakePstReadPort> fake,
                            pstimport::Request req = {}) {
  req.pstPath = pst;
  pstimport::Service svc(db, store, fake);
  return svc.run(req);
}

}  // namespace

int runPstImportCoreChecks() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QByteArray body(4096, 'P');
  const QString pst = writePst(tmp.path() + "/in", body);
  CHECK(!pst.isEmpty());

  MailDatabase db;
  QString err;
  CHECK(db.open(tmp.path() + "/mail.db", &err));
  AttachmentStore store(tmp.path() + "/attachments");

  auto fake = std::make_shared<FakePstReadPort>();
  fake->folders.insert(QStringLiteral("받은편지함"),
                       {fakeRef(QStringLiteral("e1"), QStringLiteral("A")),
                        fakeRef(QStringLiteral("e2"), QStringLiteral("B"))});
  fake->folders.insert(
      QStringLiteral("받은편지함/2024"),
      {fakeRef(QStringLiteral("e3"), QStringLiteral("C"), 2000)});
  fake->folders.insert(QStringLiteral("보낸편지함"),
                       {fakeRef(QStringLiteral("e4"), QStringLiteral("D"))});
  const pstimport::Report rep = runImport(db, store, pst, fake);
  CHECK(rep.ok);
  CHECK(rep.imported == 4);
  CHECK(rep.folders == 3);
  CHECK(rep.stem == QStringLiteral("Old"));
  CHECK(rep.skipped == 0 && rep.failed == 0);
  CHECK(fake->opened && fake->closed);
  CHECK(fake->openedPath != pst);  // COM only ever sees the temp copy
  CHECK(fake->openedPath.endsWith(QStringLiteral("Old.pst")));
  // openStore's StoreID is handed to listFolders/readMails/readMail so the
  // Windows reader can call GetItemFromID(EntryID, StoreID).
  CHECK(fake->listedStoreId == QStringLiteral("root"));
  CHECK(fake->readMailsStoreId == QStringLiteral("root"));
  CHECK(fake->readMailStoreId == QStringLiteral("root"));

  // Sidebar PST group keys: PST/<stem>/<pst folder path>.
  const QHash<QString, int> counts = db.folderCounts();
  CHECK(counts.value(QStringLiteral("PST/Old/받은편지함")) == 2);
  CHECK(counts.value(QStringLiteral("PST/Old/받은편지함/2024")) == 1);
  CHECK(counts.value(QStringLiteral("PST/Old/보낸편지함")) == 1);
  MailQuery q;
  q.folder = QStringLiteral("PST/Old");
  CHECK(db.listMails(q).size() == 4);
  // Folder filters include subfolders by design (받은편지함 + 받은편지함/2024).
  q.folder = QStringLiteral("PST/Old/받은편지함");
  CHECK(db.listMails(q).size() == 3);
  q.folder = QStringLiteral("PST/Old/받은편지함/2024");
  CHECK(db.listMails(q).size() == 1);
  CHECK(pstimport::isPstFolder(QStringLiteral("PST/Old/받은편지함")));
  CHECK(!pstimport::isPstFolder(QStringLiteral("INBOX")));
  CHECK(pstimport::storeFolder(QStringLiteral("Old"), QString()) ==
        QStringLiteral("PST/Old"));

  // Re-running the same .pst skips everything (dedupe by entry key).
  auto again = std::make_shared<FakePstReadPort>();
  again->folders = fake->folders;
  const pstimport::Report rep2 = runImport(db, store, pst, again);
  CHECK(rep2.ok && rep2.imported == 0 && rep2.skipped == 4);
  CHECK(db.countMails() == 4);

  // Original file untouched (byte-identical, still there).
  QFile src(pst);
  CHECK(src.open(QIODevice::ReadOnly));
  CHECK(src.readAll() == body);
  src.close();

  // Cancel between mails: stops cleanly and keeps what was already imported.
  auto slow = std::make_shared<FakePstReadPort>();
  slow->folders.insert(
      QStringLiteral("받은편지함"),
      {fakeRef(QStringLiteral("c1"), QStringLiteral("X")),
       fakeRef(QStringLiteral("c2"), QStringLiteral("Y")),
       fakeRef(QStringLiteral("c3"), QStringLiteral("Z"))});
  const QString pst2 = writePst(tmp.path() + "/in2", body,
                                QStringLiteral("Cancel.pst"));
  pstimport::Request req;
  req.pstPath = pst2;
  pstimport::Service svc(db, store, slow);
  svc.setCanceled([slow]() { return slow->readMailCalls >= 1; });
  const pstimport::Report rep3 = svc.run(req);
  CHECK(rep3.canceled);
  CHECK(!rep3.ok);
  CHECK(rep3.imported == 1);
  CHECK(rep3.summary().contains(QStringLiteral("취소")));
  db.close();
  return g_failures;
}

int runPstImportErrorChecks();
int runPstImportUiChecks();
int runPstImportPartialChecks();
int runPstImportAttachCountChecks();
int runPstImportSameNameChecks();
int runPstImportLegacyChecks();

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  runPstImportCoreChecks();
  runPstImportErrorChecks();
  runPstImportPartialChecks();
  runPstImportAttachCountChecks();
  runPstImportSameNameChecks();
  runPstImportLegacyChecks();
  runPstImportUiChecks();
  return finishTest("sol_pst_import_tests");
}
