#include "core/ImapSource.h"

#include "core/EmlParser.h"
#include "core/ImapClient.h"

namespace {

QString withProblem(const QString& cur, const QString& add) {
  if (cur.isEmpty()) {
    return add;
  }
  if (cur.size() >= 300) {
    return cur;
  }
  return cur + QStringLiteral(" · ") + add;
}

}  // namespace

bool ImapSource::syncMailbox(ImapClient& client, const ImapFolder& box,
                             FetchResult* res) {
  QString err;
  qint64 uidValidity = 0;
  if (!client.examine(box.rawName, &uidValidity, &err)) {
    res->error = withProblem(
        res->error,
        QStringLiteral("%1 폴더를 열지 못했습니다: %2").arg(box.name, err));
    return client.isConnected();
  }
  QVector<quint32> all;
  if (!client.uidSearchAll(&all, &err)) {
    res->error = withProblem(
        res->error,
        QStringLiteral("%1 폴더의 메일 목록을 가져오지 못했습니다: %2")
            .arg(box.name, err));
    return client.isConnected();
  }
  loadFailed(box.rawName, uidValidity);
  const QVector<quint32> uids = pickUids(all, box.rawName, uidValidity);
  const QString folder = imapCanonicalFolder(box);
  const QString retryKey =
      imapRetryMetaKey(m_cfg.host, m_cfg.account, box.rawName);
  int done = 0;
  for (const quint32 uid : uids) {
    if (m_canceled) {
      res->error = QStringLiteral("동기화를 취소했습니다.");
      return false;
    }
    ++done;
    if (m_progress) {
      m_progress(QStringLiteral("네이버 메일 가져오는 중… %1 %2/%3통")
                     .arg(box.name)
                     .arg(done)
                     .arg(uids.size()));
    }
    QByteArray raw;
    const bool fetched = client.uidFetch(uid, &raw, &err);
    if (fetched) {
      const QString key = imapSourceKey(m_cfg.host, m_cfg.account,
                                        box.rawName, uidValidity, uid);
      RawMail mail = eml::Parser::parse(raw, key);
      mail.folder = folder;
      res->mails.append(mail);
      ImapUidOrigin origin;
      origin.metaKey = retryKey;
      origin.uidValidity = uidValidity;
      origin.uid = uid;
      res->uidOrigins.append(origin);
      clearFailed(box.rawName, uidValidity, uid);
      continue;
    }
    // A single rejected message must not stop the whole sync, and it must
    // not be hidden either: count it and keep it on the folder retry list.
    addFailed(box.rawName, uidValidity, uid);
    if (!client.isConnected()) {
      res->error = withProblem(res->error, err);
      return false;
    }
    ++res->failed;
    res->error = withProblem(
        res->error, QStringLiteral("%1 UID %2 메일을 가져오지 못했습니다: %3")
                        .arg(box.name)
                        .arg(uid)
                        .arg(err));
  }
  pruneFailed(box.rawName, uidValidity, all);
  return true;
}
