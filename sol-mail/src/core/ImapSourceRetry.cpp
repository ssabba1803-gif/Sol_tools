#include "core/ImapSource.h"

#include <QStringList>
#include <QVector>

#include <algorithm>

QString imapRetryMetaKey(const QString& host, const QString& account,
                         const QString& mailbox) {
  return QStringLiteral("naver_retry_uids|") + host + QLatin1Char('|') +
         account + QLatin1Char('|') + mailbox;
}

QString imapRetryEncode(qint64 uidValidity, const QStringList& uids) {
  if (uids.isEmpty()) {
    return QString();
  }
  return QString::number(uidValidity) + QLatin1Char('|') +
         uids.join(QLatin1Char(','));
}

QStringList imapRetryDecode(const QString& value, qint64 uidValidity) {
  const int sep = value.indexOf(QLatin1Char('|'));
  if (sep <= 0 || value.left(sep).toLongLong() != uidValidity) {
    return QStringList();
  }
  return value.mid(sep + 1).split(QLatin1Char(','), Qt::SkipEmptyParts);
}

QString ImapSource::failedKey(const QString& mailbox, qint64 uidValidity) {
  return QString::number(uidValidity) + QLatin1Char('|') + mailbox;
}

void ImapSource::setFailedUidStore(FailedUidLoadFn load,
                                   FailedUidSaveFn save) {
  m_loadFailed = std::move(load);
  m_saveFailed = std::move(save);
}

int ImapSource::failedUidCount(const QString& mailbox,
                               qint64 uidValidity) const {
  return int(m_failed.value(failedKey(mailbox, uidValidity)).size());
}

void ImapSource::loadFailed(const QString& mailbox, qint64 uidValidity) {
  QSet<quint32>& set = m_failed[failedKey(mailbox, uidValidity)];
  if (!m_loadFailed) {
    return;
  }
  const QStringList stored = m_loadFailed(mailbox, uidValidity);
  for (const QString& text : stored) {
    bool ok = false;
    const quint32 uid = text.trimmed().toUInt(&ok);
    if (ok && uid > 0) {
      set.insert(uid);
    }
  }
}

void ImapSource::saveFailed(const QString& mailbox, qint64 uidValidity) {
  if (!m_saveFailed) {
    return;
  }
  const QSet<quint32> set = m_failed.value(failedKey(mailbox, uidValidity));
  QVector<quint32> sorted(set.begin(), set.end());
  std::sort(sorted.begin(), sorted.end());
  QStringList out;
  out.reserve(sorted.size());
  for (const quint32 uid : sorted) {
    out.append(QString::number(uid));
  }
  m_saveFailed(mailbox, uidValidity, out);
}

void ImapSource::addFailed(const QString& mailbox, qint64 uidValidity,
                           quint32 uid) {
  m_failed[failedKey(mailbox, uidValidity)].insert(uid);
  saveFailed(mailbox, uidValidity);
}

void ImapSource::clearFailed(const QString& mailbox, qint64 uidValidity,
                             quint32 uid) {
  const int removed = m_failed[failedKey(mailbox, uidValidity)].remove(uid);
  if (removed > 0) {
    saveFailed(mailbox, uidValidity);
  }
}

void ImapSource::pruneFailed(const QString& mailbox, qint64 uidValidity,
                             const QVector<quint32>& all) {
  const QString key = failedKey(mailbox, uidValidity);
  if (!m_failed.contains(key)) {
    return;
  }
  const QSet<quint32> alive(all.begin(), all.end());
  QSet<quint32>& set = m_failed[key];
  bool changed = false;
  for (auto it = set.begin(); it != set.end();) {
    if (alive.contains(*it)) {
      ++it;
    } else {
      it = set.erase(it);
      changed = true;
    }
  }
  if (changed) {
    saveFailed(mailbox, uidValidity);
  }
}
