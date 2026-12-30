#include <QPushButton>
#include <QTemporaryDir>

#include "Check.h"
#include "FakePstPort.h"
#include "PstTestUtil.h"
#include "core/PstBackupJournal.h"
#include "core/PstBackupService.h"
#include "ui/PstBackupDialog.h"

using namespace pstbackup;
using namespace pstfix;

void runPstCancelChecks() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString dir = tmp.path();

  // Cancel after 2 copies, then resume: journal skips the 2 copied mails.
  {
    const QString pst = dir + QStringLiteral("/cancel.pst");
    QVector<MailRef> mails;
    for (int i = 1; i <= 5; ++i) {
      mails.append(makeMail(QStringLiteral("m%1").arg(i),
                            QStringLiteral("<%1@x>").arg(i), i,
                            QStringLiteral("S%1").arg(i)));
    }
    auto port = std::make_unique<FakePstPort>();
    port->source[QStringLiteral("inbox")] = mails;
    FakePstPort* raw = port.get();
    Service svc(std::move(port));
    svc.setFreeBytes(bigFree);
    svc.setCanceled([raw]() { return raw->copyCalls >= 2; });
    Request req;
    req.pstPath = pst;
    req.inbox = true;
    const Report rep = svc.run(req);
    CHECK(!rep.ok && rep.canceled);
    CHECK(rep.copied == 2 && rep.skipped == 0);
    CHECK(rep.summary().contains(QStringLiteral("취소")));
    CHECK(lineCount(journal::pathFor(pst)) == 2);
    CHECK(raw->calls.contains(QStringLiteral("close")));

    auto port2 = std::make_unique<FakePstPort>();
    port2->source[QStringLiteral("inbox")] = mails;
    FakePstPort* raw2 = port2.get();
    Service svc2(std::move(port2));
    svc2.setFreeBytes(bigFree);
    const Report rep2 = svc2.run(req);
    CHECK(rep2.ok && rep2.copied == 3 && rep2.skipped == 2);
    CHECK(raw2->copyCalls == 3);
  }

  // Outlook not running propagates the three-tier not-running error.
  {
    auto port = std::make_unique<FakePstPort>();
    port->readyError = makeNotRunningError();
    Service svc(std::move(port));
    svc.setFreeBytes(bigFree);
    Request req;
    req.pstPath = dir + QStringLiteral("/nr.pst");
    req.inbox = true;
    const Report rep = svc.run(req);
    CHECK(!rep.ok && rep.error.code == ErrorCode::OutlookNotRunning);
  }

  // Scan failure and folder failure propagate cleanly.
  {
    auto port = std::make_unique<FakePstPort>();
    port->scanError = makeIoError(QStringLiteral("folders unavailable"));
    Service svc(std::move(port));
    svc.setFreeBytes(bigFree);
    Request req;
    req.pstPath = dir + QStringLiteral("/scan.pst");
    req.inbox = true;
    const Report rep = svc.run(req);
    CHECK(!rep.ok && rep.error.code == ErrorCode::IoError);
    CHECK(rep.error.cause.contains(QStringLiteral("folders unavailable")));
  }
  {
    auto port = std::make_unique<FakePstPort>();
    port->source[QStringLiteral("inbox")] = {
        makeMail(QStringLiteral("z1"), QString(), 1, QStringLiteral("Z"))};
    port->folderError = makeIoError(QStringLiteral("no folder"));
    Service svc(std::move(port));
    svc.setFreeBytes(bigFree);
    Request req;
    req.pstPath = dir + QStringLiteral("/folder.pst");
    req.inbox = true;
    const Report rep = svc.run(req);
    CHECK(!rep.ok && rep.error.code == ErrorCode::IoError);
  }

  // Per-mail non-fatal error: counted, remaining mails still copied.
  {
    auto port = std::make_unique<FakePstPort>();
    port->source[QStringLiteral("inbox")] = {
        makeMail(QStringLiteral("p1"), QStringLiteral("<p1@x>"), 1,
                 QStringLiteral("P1")),
        makeMail(QStringLiteral("p2"), QStringLiteral("<p2@x>"), 2,
                 QStringLiteral("P2"))};
    port->copyError = makeError(ErrorCode::Unknown, QStringLiteral("skip"),
                                QStringLiteral("move failed"),
                                QStringLiteral("retry"));
    Service svc(std::move(port));
    svc.setFreeBytes(bigFree);
    Request req;
    req.pstPath = dir + QStringLiteral("/permail.pst");
    req.inbox = true;
    const Report rep = svc.run(req);
    CHECK(rep.ok && rep.failed == 2 && rep.copied == 0);
  }

  // Validation: no scope selected, empty path.
  {
    Service svc(std::make_unique<FakePstPort>());
    Request req;
    req.pstPath = dir + QStringLiteral("/ns.pst");
    req.inbox = false;
    req.sent = false;
    const Report rep = svc.run(req);
    CHECK(!rep.ok && rep.error.code == ErrorCode::NoScope);
    Request req2;
    req2.inbox = true;
    const Report rep2 = svc.run(req2);
    CHECK(!rep2.ok && rep2.error.code == ErrorCode::BadPath);
  }

  // Destroying the dialog mid-run cancels and waits for the worker safely.
  {
    QVector<MailRef> mails;
    for (int i = 1; i <= 40; ++i) {
      mails.append(makeMail(QStringLiteral("d%1").arg(i),
                            QStringLiteral("<d%1@x>").arg(i), i,
                            QStringLiteral("D%1").arg(i)));
    }
    const QString pst = dir + QStringLiteral("/destroy.pst");
    auto* dlg = new PstBackupDialog(pst, [mails]() {
      auto p = std::make_unique<FakePstPort>();
      p->source[QStringLiteral("inbox")] = mails;
      p->copySleepMs = 20;
      return p;
    });
    dlg->startButton()->click();
    pump(60);
    CHECK(dlg->running());
    delete dlg;
    CHECK(lineCount(journal::pathFor(pst)) < 40);
  }
}
