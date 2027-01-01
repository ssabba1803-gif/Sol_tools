#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "Check.h"
#include "CleanupFixture.h"
#include "core/AttachmentStore.h"
#include "core/CleanupService.h"
#include "core/MailDatabase.h"
#include "core/MailImporter.h"
#include "core/Sha256.h"

using namespace cleanfix;

// 솔솔스 HIGH: 정리 삭제가 mail_attachments를 지우기 전에 blob 샤를 모아
// 미참조 blob/파일을 실제로 회수하고 freed 바이트를 정확히 계산하는지 검증.
int runCleanupAttachDeleteTests() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString attachRoot = tmp.path() + "/attachments";
  AttachmentStore store(attachRoot);
  MailDatabase db;
  QString err;
  CHECK(db.open(tmp.path() + "/mail.db", &err));
  MailImporter imp(db, store);
  const qint64 now = 1800000000000LL;
  const qint64 day = 24LL * 3600 * 1000;
  auto add = [&](const RawMail& m) { return imp.importMail(m, now).mailId; };
  const QByteArray uniqA = QByteArray("unique attachment A ").repeated(100);
  const QByteArray sharedS = QByteArray("shared attachment S ").repeated(50);
  QVector<qint64> ver;
  ver.append(add(makeMail("v0", "일일 보고", "bot@corp.com", now - 60 * day,
                          "INBOX", {att("a.bin", uniqA)})));
  ver.append(add(makeMail("v1", "일일 보고", "bot@corp.com", now - 58 * day,
                          "INBOX", {att("s.bin", sharedS)})));
  ver.append(add(makeMail("v2", "일일 보고", "bot@corp.com", now - 56 * day,
                          "INBOX")));
  ver.append(add(makeMail("v3", "일일 보고", "bot@corp.com", now - 54 * day,
                          "INBOX")));
  const qint64 keepId =
      add(makeMail("keep", "최근 공유 메일", "c@corp.com",
                   now - 2 * 3600 * 1000, "INBOX", {att("s.bin", sharedS)}));
  CHECK(db.countMails() == 5);
  CHECK(countFiles(attachRoot) == 2);
  const QString shaA = sha256util::sha256Hex(uniqA);
  const QString shaS = sha256util::sha256Hex(sharedS);
  const QString fileA = store.absolutePath(db.blob(shaA).relPath);
  const QString fileS = store.absolutePath(db.blob(shaS).relPath);
  CHECK(QFile::exists(fileA) && QFile::exists(fileS));
  db.markBackedUp({ver.at(0), ver.at(1), ver.at(2), ver.at(3), keepId});

  CleanupService svc(db, store);
  svc.scanAndStore(now);
  const QVector<CleanupCandidate> pending = db.pendingCandidates();
  const CleanupCandidate* verCand =
      findKind(pending, QStringLiteral("old_version"));
  CHECK(verCand != nullptr);
  if (verCand == nullptr) {
    return g_failures;
  }
  const CleanupCandidate cand = *verCand;
  CHECK(cand.mailIds.size() == 2 && cand.mailIds.contains(ver.at(0)) &&
        cand.mailIds.contains(ver.at(1)));
  const ApplyReport rep = svc.apply(cand, now);
  CHECK(rep.ok);
  CHECK(db.getMail(ver.at(0)).row.id == 0);
  CHECK(db.getMail(ver.at(1)).row.id == 0);
  CHECK(db.getMail(ver.at(2)).row.id > 0 && db.getMail(ver.at(3)).row.id > 0);
  // Unique blob A is reclaimed (row + file); shared S stays for the kept mail.
  CHECK(db.blob(shaA).sha256.isEmpty());
  CHECK(!QFile::exists(fileA));
  CHECK(db.blob(shaS).sha256 == shaS);
  CHECK(QFile::exists(fileS));
  CHECK(db.getMail(keepId).attachments.size() == 1);
  CHECK(countFiles(attachRoot) == 1);
  // freed = deleted mail rows (1024 x 2) + the attachment file removed (A).
  const qint64 expected = 2 * 1024 + uniqA.size();
  CHECK(rep.freedBytes == expected);
  CHECK(rep.message.contains(QStringLiteral("메일 2건 삭제")));
  return g_failures;
}
