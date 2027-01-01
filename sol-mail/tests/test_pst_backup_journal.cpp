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
}
