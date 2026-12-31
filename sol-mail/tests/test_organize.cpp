#include <QApplication>
#include <QTemporaryDir>

#include "Check.h"
#include "StoreFixture.h"
#include "core/AttachmentStore.h"
#include "core/MailDatabase.h"
#include "core/MailImporter.h"

using namespace storefix;

namespace savefix {
void uniqueNameCases(const QString& dir);
void saveAllCases(const QString& base);
void panelCases(const QString& base);
}  // namespace savefix

namespace {

void dbCases(const QString& dir) {
  MailDatabase db;
  QString err;
  CHECK(db.open(dir + "/organize.db", &err));
  AttachmentStore store(dir + "/att");
  MailImporter imp(db, store);
  const qint64 now = 1700000000000LL;
  const qint64 a = imp.importMail(
      mail("a", "제목 A", "김", "a@x.com", "me@x.com", now - 3000, "INBOX",
           "본문 alphamango"), now).mailId;
  const qint64 b = imp.importMail(
      mail("b", "제목 B", "이", "b@x.com", "me@x.com", now - 2000, "INBOX",
           "본문 B"), now).mailId;
  const qint64 c = imp.importMail(
      mail("c", "제목 C", "박", "c@x.com", "me@x.com", now - 1000, "INBOX",
           "본문 zebrapple"), now).mailId;
  CHECK(a > 0 && b > 0 && c > 0);
  // Delete key → 지운편지함 (local DB folder move only).
  CHECK(db.moveToFolder({a, b}, QStringLiteral("Deleted")) == 2);
  CHECK(db.getMail(a).row.folder == QStringLiteral("Deleted"));
  CHECK(db.getMail(b).row.folder == QStringLiteral("Deleted"));
  CHECK(db.folderCounts().value(QStringLiteral("INBOX")) == 1);
  CHECK(db.folderCounts().value(QStringLiteral("Deleted")) == 2);
  CHECK(db.moveToFolder({a}, QStringLiteral("Deleted")) == 0);
  CHECK(db.moveToFolder({}, QStringLiteral("Deleted")) == 0);
  // Ctrl+Q / Ctrl+U bulk read-state toggle.
  CHECK(db.setReadState({a, b}, true, now) == 2);
  CHECK(db.getMail(a).row.isRead && db.getMail(b).row.isRead);
  CHECK(!db.getMail(c).row.isRead);
  CHECK(db.setReadState({a, b}, true, now) == 0);
  CHECK(db.setReadState({a}, false, now) == 1);
  CHECK(!db.getMail(a).row.isRead && db.getMail(b).row.isRead);
  // Shift+Delete → permanent local DB removal (mails + FTS + links).
  CHECK(db.deleteMails({c}) == 1);
  CHECK(db.getMail(c).row.id == 0);
  CHECK(db.deleteMails({c}) == 0);
  MailQuery qc;
  qc.text = QStringLiteral("zebrapple");
  qc.limit = 10;
  CHECK(db.listMails(qc).isEmpty());
  MailQuery qa;
  qa.text = QStringLiteral("alphamango");
  qa.limit = 10;
  CHECK(db.listMails(qa).size() == 1);
  CHECK(db.countMails() == 2);
  db.close();
}

}  // namespace

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  dbCases(tmp.path());
  savefix::uniqueNameCases(tmp.path() + "/unique");
  savefix::saveAllCases(tmp.path() + "/save");
  savefix::panelCases(tmp.path() + "/save");
  return finishTest("sol_organize_tests");
}
