#include <QFile>
#include <QTemporaryDir>

#include "Check.h"
#include "FakePstPort.h"
#include "PstTestUtil.h"
#include "core/PstBackupJournal.h"
#include "core/PstBackupService.h"

using namespace pstbackup;
using namespace pstfix;

void runPstErrorChecks() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString dir = tmp.path();

  // DLP / policy block from AddStoreEx -> three-tier guidance.
  {
    auto port = std::make_unique<FakePstPort>();
    port->openError = makePolicyError(QStringLiteral("E_ACCESSDENIED"));
    FakePstPort* raw = port.get();
    Service svc(std::move(port));
    svc.setFreeBytes(bigFree);
    Request req;
    req.pstPath = dir + QStringLiteral("/policy.pst");
    req.inbox = true;
    const Report rep = svc.run(req);
    CHECK(!rep.ok && rep.error.code == ErrorCode::PolicyBlocked);
    CHECK(rep.error.cause.contains(QStringLiteral("보안 정책")));
    CHECK(rep.error.text().contains(QStringLiteral("①")));
    CHECK(rep.error.text().contains(QStringLiteral("②")));
    CHECK(rep.error.text().contains(QStringLiteral("③")));
    CHECK(raw->copyCalls == 0);
    CHECK(!QFile::exists(journal::pathFor(req.pstPath)));
    CHECK(raw->keepMounted);  // kept mounted as requested
  }

  // Disk full precheck: estimated size exceeds free space, nothing copied.
  {
    auto port = std::make_unique<FakePstPort>();
    port->source[QStringLiteral("inbox")] = {
        makeMail(QStringLiteral("a"), QStringLiteral("<a@x>"), 1,
                 QStringLiteral("A"), 2 * 1024 * 1024),
        makeMail(QStringLiteral("b"), QStringLiteral("<b@x>"), 2,
                 QStringLiteral("B"), 2 * 1024 * 1024)};
    FakePstPort* raw = port.get();
    Service svc(std::move(port));
    svc.setFreeBytes([](const QString&) { return qint64(1024); });
    Request req;
    req.pstPath = dir + QStringLiteral("/full.pst");
    req.inbox = true;
    const Report rep = svc.run(req);
    CHECK(!rep.ok && rep.error.code == ErrorCode::DiskFull);
    CHECK(rep.error.cause.contains(QStringLiteral("MB")));
    CHECK(rep.error.action.contains(QStringLiteral("이어서")));
    CHECK(raw->copyCalls == 0 && raw->openedPath.isEmpty());
  }

  // Disk full during copy: partial journal saved, fatal abort.
  {
    auto port = std::make_unique<FakePstPort>();
    port->source[QStringLiteral("inbox")] = {
        makeMail(QStringLiteral("c1"), QStringLiteral("<1@x>"), 1,
                 QStringLiteral("1")),
        makeMail(QStringLiteral("c2"), QStringLiteral("<2@x>"), 2,
                 QStringLiteral("2")),
        makeMail(QStringLiteral("c3"), QStringLiteral("<3@x>"), 3,
                 QStringLiteral("3")),
        makeMail(QStringLiteral("c4"), QStringLiteral("<4@x>"), 4,
                 QStringLiteral("4"))};
    port->diskFullOnCopy = 3;
    FakePstPort* raw = port.get();
    Service svc(std::move(port));
    svc.setFreeBytes(bigFree);
    Request req;
    req.pstPath = dir + QStringLiteral("/midfull.pst");
    req.inbox = true;
    const Report rep = svc.run(req);
    CHECK(!rep.ok && rep.error.code == ErrorCode::DiskFull);
    CHECK(rep.copied == 2 && rep.failed == 1);
    CHECK(lineCount(journal::pathFor(req.pstPath)) == 2);
    CHECK(raw->copyCalls == 3);
    CHECK(raw->calls.contains(QStringLiteral("close")));
  }
}
