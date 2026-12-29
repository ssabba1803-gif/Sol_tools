#pragma once

#include <QDir>
#include <QDirIterator>

#include "core/CleanupService.h"
#include "core/MailTypes.h"

namespace cleanfix {

inline RawMail makeMail(const QString& key, const QString& subject,
                        const QString& fromAddr, qint64 sentAt,
                        const QString& folder,
                        const QVector<RawAttachment>& atts = {}) {
  RawMail m;
  m.sourceKey = key;
  m.subject = subject;
  m.fromName = QStringLiteral("발신자");
  m.fromAddr = fromAddr;
  m.to = QStringList{QStringLiteral("서형솔 <me@corp.com>")};
  m.sentAt = sentAt;
  m.folder = folder;
  m.bodyText = QStringLiteral("본문 ") + subject;
  m.sizeBytes = 1024;
  m.attachments = atts;
  return m;
}

inline RawAttachment att(const QString& name, const QByteArray& data) {
  RawAttachment a;
  a.name = name;
  a.mime = QStringLiteral("application/octet-stream");
  a.data = data;
  return a;
}

inline int countFiles(const QString& dir) {
  int n = 0;
  QDirIterator it(dir, QDir::Files, QDirIterator::Subdirectories);
  while (it.hasNext()) {
    it.next();
    ++n;
  }
  return n;
}

inline const CleanupCandidate* findKind(const QVector<CleanupCandidate>& v,
                                        const QString& kind) {
  for (const CleanupCandidate& c : v) {
    if (c.kind == kind) {
      return &c;
    }
  }
  return nullptr;
}

}  // namespace cleanfix
