#pragma once

#include <QByteArray>
#include <QString>

struct StoredAttachment {
  QString sha256;
  QString relPath;  // relative to attachments root, e.g. 2026/12/<sha16>_a.png
  bool reused = false;
  qint64 sizeBytes = 0;
};

// Stores attachments under attachments/YYYY/MM/ with SHA-256 dedupe:
// the same content is written to disk exactly once and linked to every mail.
class AttachmentStore {
 public:
  explicit AttachmentStore(const QString& root);
  StoredAttachment store(const QByteArray& data, const QString& name,
                         qint64 sentAtMs);
  QString absolutePath(const QString& relPath) const;
  bool compress(const QString& relPath, QString* newRel, qint64* newSize,
                bool removeSource = true);
  bool removeFile(const QString& relPath);
  QString root() const { return m_root; }

 private:
  QString m_root;
};
