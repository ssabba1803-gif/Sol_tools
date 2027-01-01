#include "core/MailImporter.h"

#include "core/AttachmentVisibility.h"
#include "core/Sha256.h"

MailImporter::MailImporter(MailDatabase& db, AttachmentStore& store)
    : m_db(db), m_store(store) {}

ImportStats MailImporter::importMail(const RawMail& raw, qint64 nowMs) {
  ImportStats st;
  if (raw.sourceKey.isEmpty() || m_db.hasSourceKey(raw.sourceKey)) {
    st.duplicate = true;
    return st;
  }
  // One mail = one SAVEPOINT: any partial failure rolls the whole mail back
  // so the source key is not recorded and the next run can retry it.
  if (!m_db.exec(QStringLiteral("SAVEPOINT import_mail;"))) {
    st.failed = true;
    return st;
  }
  // has_attach counts only real attachments: inline cid: body images
  // (signature / business card / screenshot) are not attachments.
  const int attachCount =
      attachvis::visibleCount(raw.attachments, raw.bodyHtml);
  const qint64 id = m_db.insertMail(raw, attachCount, nowMs);
  if (id < 0) {
    m_db.exec(QStringLiteral("ROLLBACK TO import_mail; RELEASE import_mail;"));
    st.failed = true;
    return st;
  }
  QStringList attachNames;
  QStringList newFiles;
  bool failed = false;
  for (const RawAttachment& a : raw.attachments) {
    const QString sha = sha256util::sha256Hex(a.data);
    QString rel;
    const BlobRow existing = m_db.blob(sha);
    if (!existing.sha256.isEmpty()) {
      rel = existing.relPath;
      ++st.reusedBlobs;
    } else {
      const StoredAttachment s = m_store.store(a.data, a.name, raw.sentAt);
      if (s.relPath.isEmpty()) {
        failed = true;
        break;
      }
      rel = s.relPath;
      if (s.reused) {
        ++st.reusedBlobs;
      } else {
        ++st.newBlobs;
        newFiles.append(s.relPath);
      }
      if (!m_db.insertBlob(sha, rel, a.data.size(), nowMs)) {
        failed = true;
        break;
      }
    }
    if (!m_db.insertMailAttachment(id, sha, a)) {
      failed = true;
      break;
    }
    attachNames.append(a.name);
  }
  if (failed) {
    m_db.exec(QStringLiteral("ROLLBACK TO import_mail; RELEASE import_mail;"));
    for (const QString& rel : newFiles) {
      m_store.removeFile(rel);
    }
    st.failed = true;
    return st;
  }
  m_db.setFts(id, raw, attachNames);
  if (!m_db.exec(QStringLiteral("RELEASE import_mail;"))) {
    m_db.exec(QStringLiteral("ROLLBACK TO import_mail; RELEASE import_mail;"));
    for (const QString& rel : newFiles) {
      m_store.removeFile(rel);
    }
    st.failed = true;
    return st;
  }
  st.mailId = id;
  return st;
}
