#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "Check.h"
#include "core/AttachmentStore.h"
#include "core/CleanupService.h"
#include "core/MailDatabase.h"

int runCleanupAttachDeleteTests();

int runCleanupTxTests() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  MailDatabase closedDb;
  AttachmentStore store(tmp.path() + "/attachments");
  QDir().mkpath(tmp.path() + "/attachments");
  const QString rel = QStringLiteral("2026/12/sample.bin");
  QDir().mkpath(tmp.path() + "/attachments/2026/12");
  const QString abs = store.absolutePath(rel);
  QFile f(abs);
  CHECK(f.open(QIODevice::WriteOnly));
  f.write("keep-me");
  f.close();
  CleanupService svc(closedDb, store);
  CleanupCandidate c;
  c.id = 1;
  c.action = QStringLiteral("delete");
  c.mailIds = {1};
  c.sha256 = QStringLiteral("deadbeef");
  const ApplyReport rep = svc.apply(c, 0);
  CHECK(!rep.ok);
  CHECK(rep.message.contains(QStringLiteral("트랜잭션")));
  CHECK(QFile::exists(abs));
  runCleanupAttachDeleteTests();
  return g_failures;
}
