#pragma once

#include <QDir>
#include <QDirIterator>

#include "core/MailTypes.h"

namespace storefix {

inline RawAttachment att(const QString& name, const QByteArray& data,
                         const QString& mime =
                             QStringLiteral("application/octet-stream")) {
  RawAttachment a;
  a.name = name;
  a.mime = mime;
  a.data = data;
  return a;
}

inline RawMail mail(const QString& key, const QString& subject,
                    const QString& fromName, const QString& fromAddr,
                    const QString& to, qint64 sentAt, const QString& folder,
                    const QString& text,
                    const QVector<RawAttachment>& atts = {}) {
  RawMail m;
  m.sourceKey = key;
  m.subject = subject;
  m.fromName = fromName;
  m.fromAddr = fromAddr;
  m.to = QStringList{to};
  m.sentAt = sentAt;
  m.folder = folder;
  m.bodyText = text;
  m.sizeBytes = text.toUtf8().size() + 100;
  m.attachments = atts;
  return m;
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

}  // namespace storefix
