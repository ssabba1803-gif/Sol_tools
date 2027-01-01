#pragma once

#include <QHash>
#include <QString>

// Local restore ledger: records which backup mails were already APPENDed to
// the Naver INBOX so running the same backup again skips them.
class ImapRestoreJournal {
 public:
  explicit ImapRestoreJournal(const QString& path);
  bool load(QString* err);
  bool contains(const QString& key) const { return m_items.contains(key); }
  void add(const QString& key, qint64 nowMs);
  bool save(QString* err) const;
  int size() const { return int(m_items.size()); }

 private:
  QString m_path;
  QHash<QString, qint64> m_items;
};
