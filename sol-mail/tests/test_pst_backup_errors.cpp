#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "Check.h"
#include "FakePstPort.h"
#include "PstTestUtil.h"
#include "core/PstBackupJournal.h"
#include "core/PstBackupService.h"
#include "core/PstPath.h"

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

  // Path normalization: slashes, case, quotes, \\?\ long-path prefix.
  CHECK(pstpath::normalizePstPath("C:\\Backup\\a.pst") ==
        "C:/Backup/a.pst");
  CHECK(pstpath::normalizePstPath("\"D:/My Mail/x.pst\"") ==
        "D:/My Mail/x.pst");
  CHECK(pstpath::samePstPath("C:\\Backup\\A.PST", "c:/backup/a.pst"));
  CHECK(pstpath::samePstPath("\\\\?\\C:\\Backup\\a.pst",
                             "C:/Backup/a.pst"));
  CHECK(!pstpath::samePstPath("C:/Backup/a.pst", "C:/Backup/b.pst"));
  CHECK(!pstpath::samePstPath("", "C:/Backup/a.pst"));
  CHECK(pstpath::normalizePstPath("\\\\?\\UNC\\srv\\share\\a.pst")
            .endsWith("srv/share/a.pst"));

  // Corrupt journal lines are skipped; valid keys still skip copies.
  {
    const QString pst = dir + QStringLiteral("/recover.pst");
    QFile jf(journal::pathFor(pst));
    CHECK(jf.open(QIODevice::WriteOnly));
    QByteArray lines("\xEF\xBB\xBF", 3);
    lines += "# comment\n";
    lines += QByteArray("\x00\xff garbage\n", 11);
    lines += "m:<a@x>|2000\te1\t<a@x>\t2000\n";
    lines += "m:<a@x>|2000\te1\t<a@x>\t2000\n";
    lines += "e:e2\te2\t\t3000\n";
    jf.write(lines);
    jf.close();
    const journal::Journal jr = journal::load(journal::pathFor(pst));
    CHECK(jr.keys.size() == 2 && jr.lines.size() == 2);
    CHECK(journal::save(journal::pathFor(pst), jr.lines));
    CHECK(!journal::save(QString(), jr.lines));
    auto port = std::make_unique<FakePstPort>();
    port->source[QStringLiteral("inbox")] = {
        makeMail(QStringLiteral("e1"), QStringLiteral("<a@x>"), 2000,
                 QStringLiteral("A")),
        makeMail(QStringLiteral("e3"), QString(), 3000, QStringLiteral("C"))};
    Service svc(std::move(port));
    svc.setFreeBytes(bigFree);
    Request req;
    req.pstPath = pst;
    req.inbox = true;
    const Report rep = svc.run(req);
    CHECK(rep.ok && rep.skipped == 1 && rep.copied == 1);
    CHECK(lineCount(journal::pathFor(pst)) == 3);
  }
  // A directory named *.pst is rejected up front.
  {
    const QString dpath = dir + QStringLiteral("/folder.pst");
    CHECK(QDir().mkpath(dpath));
    Service svc(std::make_unique<FakePstPort>());
    Request req;
    req.pstPath = dpath;
    req.inbox = true;
    const Report rep = svc.run(req);
    CHECK(!rep.ok && rep.error.code == ErrorCode::BadPath);
  }
}
