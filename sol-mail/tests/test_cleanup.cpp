#include <QCoreApplication>
#include <QTemporaryDir>

#include "Check.h"
#include "CleanupFixture.h"
#include "core/AttachmentStore.h"
#include "core/CleanupService.h"
#include "core/MailDatabase.h"
#include "core/MailImporter.h"

using namespace cleanfix;

int runCleanupTxTests();

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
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

  // 1) old notification (90+ days, Info, noreply).
  const qint64 notifId =
      add(makeMail("n1", "[공지] 시스템 점검 안내", "noreply@corp.com",
                   now - 120 * day, "INBOX"));
  db.updateClassification(
      notifId, Classification{Priority::Info, "점검", "", true}, 1);
  // 2) duplicate attachment: older copy suggested, newest kept.
  const QByteArray shared =
      QByteArray("duplicate attachment payload ").repeated(2000);
  const qint64 dupOld = add(makeMail("d1", "회신: 견적서", "a@corp.com",
                                     now - 20 * day, "INBOX",
                                     {att("quote.bin", shared)}));
  const qint64 dupNew = add(makeMail("d2", "견적서 최종", "a@corp.com",
                                     now - day, "INBOX",
                                     {att("quote.bin", shared)}));
  CHECK(countFiles(attachRoot) == 1);  // SHA-256 dedupe: stored once.
  // 3) large attachment (5MB+, 30+ days) -> compress suggestion.
  const QByteArray big(6 * 1024 * 1024, '\0');
  const qint64 bigId = add(makeMail("l1", "대용량 장비 매뉴얼", "b@corp.com",
                                    now - 40 * day, "INBOX",
                                    {att("manual.bin", big)}));
  // 4) old version thread: 4 mails same subject -> keep latest 2.
  QVector<qint64> verIds;
  for (int i = 0; i < 4; ++i) {
    verIds.append(add(makeMail(QStringLiteral("v%1").arg(i),
                               QStringLiteral("일일 진행 보고"),
                               QStringLiteral("bot@corp.com"),
                               now - (60 - i * 2) * day, "INBOX")));
  }
  // 5) recent unrelated mail -> must never be proposed.
  const qint64 keepId = add(makeMail("k1", "오늘 회의 안내", "c@corp.com",
                                     now - 2 * 3600 * 1000, "INBOX"));
  CHECK(db.countMails() == 9);
  // Cleanup only targets mails that are backed up (pinned=0 AND backed_up=1).
  db.markBackedUp({notifId, dupOld, dupNew, bigId, verIds.at(0),
                   verIds.at(1), verIds.at(2), verIds.at(3), keepId}, now);

  CleanupService svc(db, store);
  const QVector<CleanupCandidate> cands = svc.scan(now);
  std::cout << "scan candidates=" << cands.size() << "\n";
  CHECK(findKind(cands, QStringLiteral("old_notification")) != nullptr);
  CHECK(findKind(cands, QStringLiteral("duplicate_attachment")) != nullptr);
  CHECK(findKind(cands, QStringLiteral("large_attachment")) != nullptr);
  CHECK(findKind(cands, QStringLiteral("old_version")) != nullptr);
  const CleanupCandidate* dup =
      findKind(cands, QStringLiteral("duplicate_attachment"));
  CHECK(dup->mailIds.size() == 1 && dup->mailIds.first() == dupOld);
  CHECK(!dup->mailIds.contains(dupNew));
  const CleanupCandidate* large =
      findKind(cands, QStringLiteral("large_attachment"));
  CHECK(large->action == QStringLiteral("compress") &&
        !large->sha256.isEmpty() && large->bytes >= 5LL * 1024 * 1024);
  const CleanupCandidate* ver = findKind(cands, QStringLiteral("old_version"));
  CHECK(ver->mailIds.size() == 2 && ver->mailIds.contains(verIds.at(0)) &&
        ver->mailIds.contains(verIds.at(1)));
  for (const CleanupCandidate& c : cands) {
    CHECK(!c.mailIds.contains(keepId));
    CHECK(!c.mailIds.contains(bigId) || c.action == QStringLiteral("compress"));
  }

  // scan stores pending candidates only: zero automatic deletion.
  const int n = svc.scanAndStore(now);
  CHECK(n == cands.size() && db.countMails() == 9);
  CHECK(db.pendingCandidateCount() == n && countFiles(attachRoot) == 2);
  CHECK(db.meta(QStringLiteral("last_cleanup_scan_at")).toLongLong() == now);

  // Apply compress on the large attachment (use stored candidate ids).
  const int beforePending = db.pendingCandidateCount();
  const QVector<CleanupCandidate> pend = db.pendingCandidates();
  const CleanupCandidate pLarge =
      *findKind(pend, QStringLiteral("large_attachment"));
  const CleanupCandidate pDup =
      *findKind(pend, QStringLiteral("duplicate_attachment"));
  const CleanupCandidate pVer =
      *findKind(pend, QStringLiteral("old_version"));
  const ApplyReport cr = svc.apply(pLarge, now);
  CHECK(cr.ok && cr.freedBytes > 5LL * 1024 * 1024);
  const BlobRow afterBig = db.blob(pLarge.sha256);
  CHECK(afterBig.compressed &&
        afterBig.relPath.endsWith(QStringLiteral(".gz")));
  CHECK(afterBig.sizeBytes < 1024 * 1024);
  CHECK(db.getMail(bigId).attachments.first().compressed);
  CHECK(db.pendingCandidateCount() == beforePending - 1);

  // Apply duplicate cleanup -> only the attachment link is detached from
  // the older mail; the mail itself stays and the newest copy + blob remain.
  const ApplyReport dr = svc.apply(pDup, now);
  CHECK(dr.ok && db.getMail(dupOld).row.id > 0);
  CHECK(db.getMail(dupOld).attachments.isEmpty());
  CHECK(db.getMail(dupNew).row.id > 0 &&
        db.getMail(dupNew).attachments.size() == 1);
  CHECK(countFiles(attachRoot) == 2);
  const ApplyReport vr = svc.apply(pVer, now);
  CHECK(vr.ok && db.getMail(verIds.at(0)).row.id == 0);
  CHECK(db.getMail(verIds.at(1)).row.id == 0);
  CHECK(db.getMail(verIds.at(2)).row.id > 0 &&
        db.getMail(verIds.at(3)).row.id > 0);
  const QVector<CleanupCandidate> pend2 = db.pendingCandidates();
  const CleanupCandidate* notif =
      findKind(pend2, QStringLiteral("old_notification"));
  CHECK(notif != nullptr && notif->mailIds.contains(notifId));
  const ApplyReport nr = svc.apply(*notif, now);
  CHECK(nr.ok && db.getMail(notifId).row.id == 0);
  CHECK(db.getMail(keepId).row.id > 0 && db.pendingCandidates().isEmpty());

  // Dismiss: candidate disappears without touching the mail.
  const RawMail n2 = makeMail("n2", "[알림] 월간 점검 안내", "noreply@corp.com",
                              now - 130 * day, "INBOX");
  const qint64 notif2 = add(n2);
  db.updateClassification(
      notif2, Classification{Priority::Info, "점검", "", true}, 1);
  db.markBackedUp({notif2}, now + 1000);
  svc.scanAndStore(now + 1000);
  const QVector<CleanupCandidate> again = db.pendingCandidates();
  CHECK(!again.isEmpty());
  const qint64 pendingBeforeDismiss = db.pendingCandidateCount();
  svc.dismiss(again.first().id);
  CHECK(db.pendingCandidateCount() == pendingBeforeDismiss - 1);
  CHECK(db.countMails() == 7);  // duplicate-mail stays after link-only cleanup
  runCleanupTxTests();
  return finishTest("sol_cleanup_tests");
}
