#include <QApplication>
#include <QDateTime>
#include <QFile>
#include <QTemporaryDir>

#include "Check.h"
#include "FakePstPort.h"
#include "PstTestUtil.h"
#include "core/AppPaths.h"
#include "core/PstBackupJournal.h"
#include "core/PstBackupService.h"

using namespace pstbackup;
using namespace pstfix;

void runPstErrorChecks();
void runPstCancelChecks();
void runPstJournalStaleChecks();
void runPstUiChecks();

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString pst = tmp.path() + QStringLiteral("/SolMail_Archive_2026.pst");

  // 1) Full flow: inbox 3 + sent 2 = 5 copied, journal recorded, progress.
  {
    auto port = std::make_unique<FakePstPort>();
    port->source[QStringLiteral("inbox")] = sampleInbox();
    port->source[QStringLiteral("sent")] = sampleSent();
    FakePstPort* raw = port.get();
    Service svc(std::move(port));
    svc.setFreeBytes(bigFree);
    QVector<Progress> seen;
    svc.setProgress([&seen](const Progress& p) { seen.append(p); });
    Request req;
    req.pstPath = pst;
    req.inbox = true;
    req.sent = true;
    const Report rep = svc.run(req);
    CHECK(rep.ok && !rep.canceled && rep.copied == 5 && rep.skipped == 0);
    CHECK(rep.failed == 0 && rep.total == 5);
    CHECK(raw->openedPath == pst);
    CHECK(raw->dest[QStringLiteral("f:받은편지함")].size() == 3);
    CHECK(raw->dest[QStringLiteral("f:보낸편지함")].size() == 2);
    CHECK(raw->keepMounted && !raw->removed);
    CHECK(!seen.isEmpty());
    CHECK(seen.last().done == 2 && seen.last().total == 2);
    CHECK(seen.last().text().contains(QStringLiteral("보낸편지함")));
    CHECK(rep.summary().contains(QStringLiteral("복사 5")));
    const QString jr = readText(journal::pathFor(pst));
    CHECK(jr.count(QLatin1Char('\n')) == 5);
    CHECK(jr.contains(QStringLiteral("e3")));
  }

  // 2) Re-run on the same PST: journal skips all 5, zero copies made.
  {
    auto port = std::make_unique<FakePstPort>();
    port->source[QStringLiteral("inbox")] = sampleInbox();
    port->source[QStringLiteral("sent")] = sampleSent();
    FakePstPort* raw = port.get();
    Service svc(std::move(port));
    svc.setFreeBytes(bigFree);
    Request req;
    req.pstPath = pst;
    req.inbox = true;
    req.sent = true;
    const Report rep = svc.run(req);
    CHECK(rep.ok && rep.copied == 0 && rep.skipped == 5);
    CHECK(raw->copyCalls == 0);
    CHECK(raw->dest[QStringLiteral("f:받은편지함")].isEmpty());
  }

  // 3) No journal file: destination scan keys still skip copies.
  {
    QTemporaryDir d2;
    const QString pst2 = d2.path() + QStringLiteral("/fresh.pst");
    auto port = std::make_unique<FakePstPort>();
    port->source[QStringLiteral("inbox")] = sampleInbox();
    port->dest[QStringLiteral("f:받은편지함")].insert(
        mailKey(sampleInbox().at(0)));
    port->dest[QStringLiteral("f:받은편지함")].insert(
        mailKey(sampleInbox().at(1)));
    FakePstPort* raw = port.get();
    Service svc(std::move(port));
    svc.setFreeBytes(bigFree);
    Request req;
    req.pstPath = pst2;
    req.inbox = true;
    const Report rep = svc.run(req);
    CHECK(rep.ok && rep.copied == 1 && rep.skipped == 2);
    CHECK(raw->copyCalls == 1);
  }

  // 4) Default path suggestion, extension completion, keepMounted false.
  {
    apppaths::setDataDirOverride(tmp.path());
    const QString dp = defaultPstPath();
    const QString year =
        QDateTime::currentDateTime().toString(QStringLiteral("yyyy"));
    CHECK(dp.startsWith(apppaths::defaultBackupDir()));
    CHECK(dp.endsWith(QStringLiteral("SolMail_Archive_%1.pst").arg(year)));
    QTemporaryDir d3;
    auto port = std::make_unique<FakePstPort>();
    port->source[QStringLiteral("inbox")] = sampleInbox().mid(0, 1);
    FakePstPort* raw = port.get();
    Service svc(std::move(port));
    svc.setFreeBytes(bigFree);
    Request req;
    req.pstPath = d3.path() + QStringLiteral("/noext");
    req.inbox = true;
    req.keepMounted = false;
    const Report rep = svc.run(req);
    CHECK(rep.ok && rep.pstPath.endsWith(QStringLiteral(".pst")));
    CHECK(raw->removed && !raw->keepMounted);
  }

  // 5) Default port (stub on Linux): clear three-tier not-running error.
  {
    QTemporaryDir d4;
    Service svc(createPort());
    Request req;
    req.pstPath = d4.path() + QStringLiteral("/x.pst");
    const Report rep = svc.run(req);
    CHECK(!rep.ok && rep.error.code == ErrorCode::OutlookNotRunning);
    CHECK(!rep.error.title.isEmpty());
    CHECK(!rep.error.cause.isEmpty());
    CHECK(!rep.error.action.isEmpty());
    CHECK(rep.error.text().contains(QStringLiteral("①")));
    CHECK(rep.error.text().contains(QStringLiteral("③")));
    CHECK(rep.summary() == rep.error.text());
  }

  runPstErrorChecks();
  runPstCancelChecks();
  runPstJournalStaleChecks();
  runPstUiChecks();
  return finishTest("sol_pst_tests");
}
