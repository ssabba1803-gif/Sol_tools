#include <QApplication>
#include <QDateTime>

#include "core/CleanupService.h"

#include "Check.h"
#include "WindowFixture.h"
#include "ui/CleanupDialog.h"
#include "ui/MailListView.h"
#include "ui/MainWindow.h"

using namespace winfix;

int runWindowCleanupChecks(const QString& dataDir) {
  MainWindow w2(dataDir);
  w2.show();
  pump(100);
  MailDatabase db2;
  QString err;
  CHECK(db2.open(apppaths::dbPath(), &err));
  RawMail old = make("old", "[공지] 오래된 점검 안내", "me@corp.com",
                     QDateTime::currentMSecsSinceEpoch() - 120LL * 86400000,
                     "INBOX");
  old.fromAddr = QStringLiteral("noreply@corp.com");
  AttachmentStore st2(apppaths::attachmentsDir());
  MailImporter imp2(db2, st2);
  const qint64 oldId = imp2.importMail(old, 0).mailId;
  db2.markBackedUp({oldId}, 1);
  db2.updateClassification(oldId,
                           Classification{Priority::Info, "공지", "", true},
                           1);
  CleanupService cs(db2, st2);
  const int n = cs.scanAndStore(QDateTime::currentMSecsSinceEpoch());
  CHECK(n >= 1 && db2.pendingCandidateCount() >= 1);
  CHECK(db2.getMail(oldId).row.id > 0);  // zero automatic deletion
  const qint64 oldCandId = db2.pendingCandidates().first().id;
  db2.close();
  QMetaObject::invokeMethod(&w2, "onCleanupBanner");
  pump(80);
  CleanupDialog* dlg = w2.findChild<CleanupDialog*>();
  CHECK(dlg != nullptr);
  w2.selectSidebarKey(QStringLiteral("cleanup"));
  pump(60);
  CHECK(w2.listView()->selectableCount() == 1);
  QMetaObject::invokeMethod(&w2, "onCleanupApply", Q_ARG(qint64, oldCandId));
  pump(80);
  CHECK(w2.db()->getMail(oldId).row.id == 0);
  return g_failures;
}
