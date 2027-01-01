#include <QTemporaryDir>

#include "Check.h"
#include "FakePstPort.h"
#include "PstTestUtil.h"
#include "core/PstBackupJournal.h"
#include "core/PstBackupService.h"

using namespace pstbackup;
using namespace pstfix;

// 솔솔스 HIGH: .pst만 지워지고 .solmail-index 저널이 남은 뒤 새 빈 PST가
// 만들어지면, 옛 저널로 모든 메일을 skipped 처리해 "복사 0통 · 건너뜀 N통
// 완료"로 오보하지 않고 전부 다시 복사해야 한다.
void runPstJournalStaleChecks() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString pst = tmp.path() + QStringLiteral("/SolMail_Archive.pst");
  Request req;
  req.pstPath = pst;
  req.inbox = true;
  req.sent = true;

  // 1) 정상 백업: 5통 복사 + 저널 5줄.
  {
    auto port = std::make_unique<FakePstPort>();
    port->source[QStringLiteral("inbox")] = sampleInbox();
    port->source[QStringLiteral("sent")] = sampleSent();
    Service svc(std::move(port));
    svc.setFreeBytes(bigFree);
    const Report rep = svc.run(req);
    CHECK(rep.ok && rep.copied == 5 && rep.skipped == 0);
    CHECK(lineCount(journal::pathFor(pst)) == 5);
  }

  // 2) .pst만 삭제(저널은 남음) → 새 빈 PST 생성(storeWasCreated=true).
  //    옛 저널을 버리고 5통을 모두 다시 복사해야 한다.
  {
    auto port = std::make_unique<FakePstPort>();
    port->createdStore = true;
    port->source[QStringLiteral("inbox")] = sampleInbox();
    port->source[QStringLiteral("sent")] = sampleSent();
    FakePstPort* raw = port.get();
    Service svc(std::move(port));
    svc.setFreeBytes(bigFree);
    const Report rep = svc.run(req);
    CHECK(rep.ok && !rep.canceled);
    CHECK(rep.copied == 5 && rep.skipped == 0 && rep.failed == 0);
    CHECK(rep.summary().contains(QStringLiteral("복사 5통")));
    CHECK(!rep.summary().contains(QStringLiteral("복사 0통")));
    CHECK(raw->dest[QStringLiteral("f:받은편지함")].size() == 3);
    CHECK(raw->dest[QStringLiteral("f:보낸편지함")].size() == 2);
    CHECK(lineCount(journal::pathFor(pst)) == 5);
  }

  // 3) 새 PST에 복사할 메일이 없어도 옛 저널은 빈 파일로 초기화된다.
  {
    QTemporaryDir tmp2;
    CHECK(tmp2.isValid());
    const QString pst2 = tmp2.path() + QStringLiteral("/empty.pst");
    QStringList stale;
    for (const MailRef& m : sampleInbox()) {
      stale.append(journal::lineFor(m));
    }
    CHECK(journal::save(journal::pathFor(pst2), stale));
    CHECK(lineCount(journal::pathFor(pst2)) == 3);
    auto port = std::make_unique<FakePstPort>();
    port->createdStore = true;
    Service svc(std::move(port));
    svc.setFreeBytes(bigFree);
    Request r2;
    r2.pstPath = pst2;
    r2.inbox = true;
    const Report rep = svc.run(r2);
    CHECK(rep.ok && rep.copied == 0 && rep.skipped == 0);
    CHECK(readText(journal::pathFor(pst2)).trimmed().isEmpty());
    // 다음 실행(이제는 기존 PST)에서 옛 저널이 되살아나지 않고 복사한다.
    auto port2 = std::make_unique<FakePstPort>();
    port2->source[QStringLiteral("inbox")] = sampleInbox();
    Service svc2(std::move(port2));
    svc2.setFreeBytes(bigFree);
    const Report rep2 = svc2.run(r2);
    CHECK(rep2.ok && rep2.copied == 3 && rep2.skipped == 0);
    CHECK(lineCount(journal::pathFor(pst2)) == 3);
  }

  // 4) Min/자체: 새 PST를 만든 직후 저널 초기화 전에 프로세스가 죽은 경우.
  //    생성 전에 옅 저널을 버려 두었으므로 다음 실행(PST 파일은 이제 있음)이
  //    빈 PST를 옅 저널로 건너뛰지 않고 전부 다시 복사한다.
  {
    QTemporaryDir tmp3;
    CHECK(tmp3.isValid());
    const QString pst3 = tmp3.path() + QStringLiteral("/crash.pst");
    QStringList stale;
    for (const MailRef& m : sampleInbox()) {
      stale.append(journal::lineFor(m));
    }
    CHECK(journal::save(journal::pathFor(pst3), stale));
    CHECK(lineCount(journal::pathFor(pst3)) == 3);
    // Run 1: openStore creates the new PST, then ensureFolder fails (the
    // process dies before the journal reset and folder setup finish).
    auto crashPort = std::make_unique<FakePstPort>();
    crashPort->createdStore = true;
    crashPort->folderError = makeIoError(QStringLiteral("crash point"));
    crashPort->source[QStringLiteral("inbox")] = sampleInbox();
    Service crashSvc(std::move(crashPort));
    crashSvc.setFreeBytes(bigFree);
    Request cr;
    cr.pstPath = pst3;
    cr.inbox = true;
    const Report crashRep = crashSvc.run(cr);
    CHECK(!crashRep.ok);
    CHECK(readText(journal::pathFor(pst3)).trimmed().isEmpty());
    // The freshly created (empty) PST now exists on disk.
    QFile created(pst3);
    CHECK(created.open(QIODevice::WriteOnly));
    created.write("pst");
    created.close();
    // Run 2: existing PST, not created -> the old journal must not skip.
    auto port3 = std::make_unique<FakePstPort>();
    port3->source[QStringLiteral("inbox")] = sampleInbox();
    port3->source[QStringLiteral("sent")] = sampleSent();
    Service svc3(std::move(port3));
    svc3.setFreeBytes(bigFree);
    Request r3;
    r3.pstPath = pst3;
    r3.inbox = true;
    r3.sent = true;
    const Report rep3 = svc3.run(r3);
    CHECK(rep3.ok && rep3.copied == 5 && rep3.skipped == 0);
    CHECK(lineCount(journal::pathFor(pst3)) == 5);
  }
}
