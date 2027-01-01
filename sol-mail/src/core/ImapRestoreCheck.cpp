#include <QDateTime>

#include "core/ImapClient.h"
#include "core/ImapRestore.h"
#include "core/ImapRestoreJournal.h"
#include "core/ImapRestoreUtil.h"

// Server-side duplicate guard for restore: the original account already has
// its own mails in INBOX, and a previous APPEND whose journal save failed is
// also already there. A read-only UID SEARCH HEADER Message-ID tells us
// before APPEND whether this mail is on the server; if it is, record the key
// in the journal and skip the upload.
int ImapRestoreService::checkExisting(ImapClient& client, const QString& name,
                                      const QByteArray& raw, const QString& key,
                                      ImapRestoreJournal* journal,
                                      ImapRestoreReport* rep) {
  const QString mid = imapRestoreMessageId(raw);
  if (mid.isEmpty()) {
    return 0;
  }
  QString err;
  QVector<quint32> found;
  const bool searched = client.uidSearchMessageId(mid, &found, &err);
  if (!searched && !client.isConnected()) {
    rep->error = err;
    return -1;
  }
  if (!searched) {
    ++rep->failed;
    addFailure(rep, name + QStringLiteral(": ") + err);
    return 2;
  }
  if (found.isEmpty()) {
    return 0;
  }
  ++rep->skipped;
  journal->add(key, QDateTime::currentMSecsSinceEpoch());
  if (!saveJournal(journal, rep)) {
    return -1;
  }
  return 1;
}

bool ImapRestoreService::saveJournal(ImapRestoreJournal* journal,
                                     ImapRestoreReport* rep) {
  QString jerr;
  if (journal->save(&jerr)) {
    return true;
  }
  rep->error = jerr;
  return false;
}
