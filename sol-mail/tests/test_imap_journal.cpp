#include <QDir>
#include <QFile>
#include <QStringList>
#include <QTemporaryDir>

#include "Check.h"
#include "core/ImapRestoreJournal.h"
#include "core/ImapRestoreUtil.h"

namespace {

void collectAndJournalCases() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  QDir d(tmp.path());
  CHECK(d.mkpath(QStringLiteral("mail/2026/01")));
  QFile a(d.filePath(QStringLiteral("mail/2026/01/a.eml")));
  CHECK(a.open(QIODevice::WriteOnly));
  a.write("Subject: A\r\n\r\nx");
  a.close();
  QFile b(d.filePath(QStringLiteral("mail/b.EML")));
  CHECK(b.open(QIODevice::WriteOnly));
  b.write("Subject: B\r\n\r\ny");
  b.close();
  QFile t(d.filePath(QStringLiteral("mail/note.txt")));
  CHECK(t.open(QIODevice::WriteOnly));
  t.write("no");
  t.close();
  const QStringList files =
      imapCollectEmlFiles(d.filePath(QStringLiteral("mail")));
  CHECK(files.size() == 2);
  const QStringList one =
      imapCollectEmlFiles(d.filePath(QStringLiteral("mail/2026/01/a.eml")));
  CHECK(one.size() == 1);
  CHECK(imapCollectEmlFiles(d.filePath(QStringLiteral("mail/note.txt")))
            .isEmpty());
  const QString jp = tmp.filePath(QStringLiteral("j/journal.json"));
  ImapRestoreJournal jpObj(jp);
  QString err;
  CHECK(jpObj.load(&err));
  CHECK(!jpObj.contains(QStringLiteral("k1")));
  jpObj.add(QStringLiteral("k1"), 1700000000000LL);
  CHECK(jpObj.save(&err));
  ImapRestoreJournal again(jp);
  CHECK(again.load(&err));
  CHECK(again.contains(QStringLiteral("k1")));
  CHECK(!again.contains(QStringLiteral("k2")));
  QFile bad(tmp.filePath(QStringLiteral("bad.json")));
  CHECK(bad.open(QIODevice::WriteOnly));
  bad.write("{not json");
  bad.close();
  ImapRestoreJournal corrupt(tmp.filePath(QStringLiteral("bad.json")));
  CHECK(!corrupt.load(&err));
}
}  // namespace

int runImapJournalChecks() {
  collectAndJournalCases();
  return g_failures;
}
