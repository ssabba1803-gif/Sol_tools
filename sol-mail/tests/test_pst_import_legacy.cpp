#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "Check.h"
#include "FakePstReadPort.h"

#include "core/AttachmentStore.h"
#include "core/MailDatabase.h"
#include "core/PstImportService.h"

namespace {

QString writePstBytes(const QString& dir, const QByteArray& body,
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

// Simulates a DB row written by a build before the path-hash source key:
// source_key = pst:<stem>:<EntryID>, folder = PST/<stem>/<folder>.
void insertLegacyRow(MailDatabase& db, const QString& key, const QString& entry,
                     const QString& subject) {
  RawMail m;
  m.sourceKey = key;
  m.messageId = QStringLiteral("<%1@fake>").arg(entry);
  m.subject = subject;
  m.fromName = QStringLiteral("김과장");
  m.fromAddr = QStringLiteral("kim@corp.com");
  m.sentAt = 1000;
  m.folder = QStringLiteral("PST/Archive/받은편지함");
  m.entryId = entry;
  m.bodyText = QStringLiteral("PST 본문");
  m.sizeBytes = 2048;
  db.insertMail(m, 0, 1000);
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

// Min MEDIUM: a DB from before the path-hash source key (pst:<stem>:<EntryID>)
// must not import the same PST again as duplicates: old keys are recognized,
// migrated to pst:<sourceId>:<EntryID>, and counted as skipped.
void legacyUpgradeMigrationCase() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  MailDatabase db;
  QString err;
  CHECK(db.open(tmp.path() + "/mail.db", &err));
  AttachmentStore store(tmp.path() + "/attachments");
  const QString pst = writePstBytes(tmp.path() + "/one", QByteArray(2048, 'A'),
                                    QStringLiteral("Archive.pst"));
  CHECK(!pst.isEmpty());
  insertLegacyRow(db, QStringLiteral("pst:Archive:e1"), QStringLiteral("e1"),
                  QStringLiteral("옛 메일1"));
  insertLegacyRow(db, QStringLiteral("pst:Archive:e2"), QStringLiteral("e2"),
                  QStringLiteral("옛 메일2"));
  CHECK(db.countMails() == 2);

  auto fake = std::make_shared<FakePstReadPort>();
  fake->folders.insert(
      QStringLiteral("받은편지함"),
      {fakeRef(QStringLiteral("e1"), QStringLiteral("옛 메일1")),
       fakeRef(QStringLiteral("e2"), QStringLiteral("옛 메일2")),
       fakeRef(QStringLiteral("e3"), QStringLiteral("새 메일3"), 2000)});
  const pstimport::Report r = runImport(db, store, pst, fake);
  CHECK(r.ok && !r.legacyAmbiguous);
  CHECK(r.imported == 1 && r.skipped == 2 && r.failed == 0);
  CHECK(db.countMails() == 3);
  // Legacy rows were rewritten to the new path-hash keys.
  CHECK(!db.hasSourceKey(QStringLiteral("pst:Archive:e1")));
  CHECK(!db.hasSourceKey(QStringLiteral("pst:Archive:e2")));
  CHECK(db.hasSourceKey(pstimport::pstSourceKey(pst, QStringLiteral("e1"))));
  CHECK(db.hasSourceKey(pstimport::pstSourceKey(pst, QStringLiteral("e2"))));
  CHECK(db.hasSourceKey(pstimport::pstSourceKey(pst, QStringLiteral("e3"))));

  auto again = std::make_shared<FakePstReadPort>();
  again->folders = fake->folders;
  const pstimport::Report r2 = runImport(db, store, pst, again);
  CHECK(r2.ok && r2.imported == 0 && r2.skipped == 3);
  CHECK(db.countMails() == 3);
  db.close();
}

// Same basename, another PST already on the new key format: the old basename
// rows cannot be attributed safely, so they are only skipped (never
// migrated) and the report says so explicitly.
void legacyAmbiguousCase() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  MailDatabase db;
  QString err;
  CHECK(db.open(tmp.path() + "/mail.db", &err));
  AttachmentStore store(tmp.path() + "/attachments");
  const QString pstA = writePstBytes(tmp.path() + "/one", QByteArray(2048, 'A'),
                                     QStringLiteral("Archive.pst"));
  const QString pstB = writePstBytes(tmp.path() + "/two", QByteArray(2048, 'B'),
                                     QStringLiteral("Archive.pst"));
  CHECK(!pstA.isEmpty() && !pstB.isEmpty());
  insertLegacyRow(db, QStringLiteral("pst:Archive:e1"), QStringLiteral("e1"),
                  QStringLiteral("옛 메일1"));
  RawMail other;
  other.sourceKey = pstimport::pstSourceKey(pstB, QStringLiteral("x1"));
  other.subject = QStringLiteral("다른 PST 메일");
  other.folder = QStringLiteral("PST/Archive/받은편지함");
  other.entryId = QStringLiteral("x1");
  db.insertMail(other, 0, 1000);
  CHECK(db.countMails() == 2);

  auto fake = std::make_shared<FakePstReadPort>();
  fake->folders.insert(QStringLiteral("받은편지함"),
                       {fakeRef(QStringLiteral("e1"),
                                QStringLiteral("옛 메일1"))});
  const pstimport::Report r = runImport(db, store, pstA, fake);
  CHECK(r.ok && r.legacyAmbiguous);
  CHECK(r.imported == 0 && r.skipped == 1);
  CHECK(r.warning().contains(QStringLiteral("겹쳐")));
  // Skipped via the legacy key but NOT migrated to pstA's new key.
  CHECK(db.hasSourceKey(QStringLiteral("pst:Archive:e1")));
  CHECK(!db.hasSourceKey(pstimport::pstSourceKey(pstA, QStringLiteral("e1"))));
  CHECK(db.countMails() == 2);
  db.close();
}

int runPstImportLegacyChecks() {
  legacyUpgradeMigrationCase();
  legacyAmbiguousCase();
  return g_failures;
}
