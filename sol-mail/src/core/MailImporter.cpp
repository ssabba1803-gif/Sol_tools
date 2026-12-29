#include "core/MailImporter.h"

#include "core/Sha256.h"

MailImporter::MailImporter(MailDatabase& db, AttachmentStore& store)
    : m_db(db), m_store(store) {}

ImportStats MailImporter::importMail(const RawMail& raw, qint64 nowMs) {
  ImportStats st;
  if (raw.sourceKey.isEmpty() || m_db.hasSourceKey(raw.sourceKey)) {
    st.duplicate = true;
    return st;
  }
  const qint64 id =
      m_db.insertMail(raw, int(raw.attachments.size()), nowMs);
  if (id < 0) {
    return st;
  }
  st.mailId = id;
  QStringList attachNames;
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
        continue;
      }
      rel = s.relPath;
      if (s.reused) {
        ++st.reusedBlobs;
      } else {
        ++st.newBlobs;
      }
      m_db.insertBlob(sha, rel, a.data.size(), nowMs);
    }
    m_db.insertMailAttachment(id, sha, a);
    attachNames.append(a.name);
  }
  m_db.setFts(id, raw, attachNames);
  return st;
}
