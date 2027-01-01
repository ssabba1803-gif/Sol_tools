#include "core/ImapRestore.h"

#include <QDateTime>
#include <QFile>
#include <QFileInfo>

#include "core/ErrorUtil.h"
#include "core/ImapClient.h"
#include "core/ImapRestoreJournal.h"
#include "core/ImapRestoreUtil.h"

namespace {
const qint64 kMaxRestoreFileBytes = 64LL * 1024 * 1024;
const int kMaxFailureNotes = 5;
}  // namespace

QString ImapRestoreReport::summary() const {
  return QStringLiteral("업로드 %1통 · 건너뜀 %2통 · 실패 %3통")
      .arg(uploaded)
      .arg(skipped)
      .arg(failed);
}

ImapRestoreService::ImapRestoreService(const ImapConfig& cfg,
                                       const QString& journalPath)
    : m_cfg(cfg), m_journalPath(journalPath) {}

void ImapRestoreService::addFailure(ImapRestoreReport* rep,
                                    const QString& why) {
  if (rep->failures.size() >= kMaxFailureNotes) {
    return;
  }
  rep->failures.append(why);
}

bool ImapRestoreService::processFile(ImapClient& client, const QString& path,
                                     ImapRestoreJournal* journal,
                                     ImapRestoreReport* rep) {
  const QString name = QFileInfo(path).fileName();
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) {
    ++rep->failed;
    addFailure(rep, QStringLiteral("%1: 파일을 읽을 수 없습니다.").arg(name));
    return true;
  }
  const QByteArray raw = f.read(kMaxRestoreFileBytes + 1);
  f.close();
  if (raw.isEmpty() || raw.size() > kMaxRestoreFileBytes) {
    ++rep->failed;
    addFailure(rep,
               QStringLiteral("%1: 비었거나 64MB를 넘는 메일입니다.").arg(name));
    return true;
  }
  const QString key =
      imapRestoreJournalKey(m_cfg, imapRestoreIdentity(raw));
  if (journal->contains(key)) {
    ++rep->skipped;
    return true;
  }
  const QByteArray payload = imapNormalizeCrlf(raw);
  QString err;
  const bool appended = client.appendMessage(QStringLiteral("INBOX"),
                                             payload, &err);
  if (!appended) {
    ++rep->failed;
    addFailure(rep, name + QStringLiteral(": ") + err);
    return client.isConnected();
  }
  ++rep->uploaded;
  journal->add(key, QDateTime::currentMSecsSinceEpoch());
  QString jerr;
  const bool saved = journal->save(&jerr);
  if (!saved) {
    rep->error = jerr;
    return false;
  }
  return true;
}

ImapRestoreReport ImapRestoreService::restoreFiles(
    const QStringList& emlFiles) {
  ImapRestoreReport rep;
  QString err;
  if (!imapConfigValid(m_cfg, &err)) {
    rep.error = err;
    return rep;
  }
  ImapRestoreJournal journal(m_journalPath);
  if (!journal.load(&err)) {
    rep.error = err;
    return rep;
  }
  ImapClient client(m_cfg, true);
  if (!client.connectToServer(&err)) {
    rep.error = err;
    return rep;
  }
  if (!client.login(&err)) {
    client.logout();
    rep.error = err;
    return rep;
  }
  for (const QString& file : emlFiles) {
    const bool cont = processFile(client, file, &journal, &rep);
    if (!cont) {
      break;
    }
  }
  client.logout();
  return rep;
}
