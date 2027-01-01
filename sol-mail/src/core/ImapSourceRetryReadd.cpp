#include "core/ImapSource.h"

#include <QHash>
#include <QMap>
#include <QSet>
#include <QStringList>
#include <QVector>

#include <algorithm>

#include "core/MailDatabase.h"

namespace {

QSet<quint32> decodeUidSet(const QStringList& stored) {
  QSet<quint32> out;
  for (const QString& text : stored) {
    bool ok = false;
    const quint32 uid = text.trimmed().toUInt(&ok);
    if (ok && uid > 0) {
      out.insert(uid);
    }
  }
  return out;
}

QStringList sortedUidTexts(const QSet<quint32>& uids) {
  QVector<quint32> sorted(uids.begin(), uids.end());
  std::sort(sorted.begin(), sorted.end());
  QStringList out;
  out.reserve(sorted.size());
  for (const quint32 uid : sorted) {
    out.append(QString::number(uid));
  }
  return out;
}

}  // namespace

bool imapRetryReadd(MailDatabase& db, const QVector<ImapUidOrigin>& origins,
                    const QVector<int>& indexes) {
  QMap<QString, QSet<quint32>> grouped;
  QHash<QString, qint64> validity;
  for (const int idx : indexes) {
    const bool known = idx >= 0 && idx < int(origins.size());
    if (!known) {
      continue;
    }
    const ImapUidOrigin& origin = origins.at(idx);
    if (origin.metaKey.isEmpty() || origin.uid == 0) {
      continue;
    }
    grouped[origin.metaKey].insert(origin.uid);
    validity.insert(origin.metaKey, origin.uidValidity);
  }
  bool saved = true;
  for (auto it = grouped.begin(); it != grouped.end(); ++it) {
    const QString key = it.key();
    const qint64 uidValidity = validity.value(key);
    QSet<quint32> all = decodeUidSet(
        imapRetryDecode(db.meta(key), uidValidity));
    all.unite(it.value());
    const bool ok =
        db.setMeta(key, imapRetryEncode(uidValidity, sortedUidTexts(all)));
    if (!ok) {
      saved = false;
    }
  }
  return saved;
}
