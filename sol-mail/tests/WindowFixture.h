#pragma once

#include <QDateTime>
#include <QString>

#include "core/AppPaths.h"
#include "core/AppSettings.h"
#include "core/AttachmentStore.h"
#include "core/MailDatabase.h"
#include "core/MailImporter.h"

namespace winfix {

struct WindowIds {
  qint64 info = 0;
  qint64 now = 0;
  qint64 sent = 0;
};

inline RawMail make(const QString& key, const QString& subj,
                    const QString& to, qint64 sentAt, const QString& folder) {
  RawMail m;
  m.sourceKey = key;
  m.subject = subj;
  m.fromName = QStringLiteral("발신자");
  m.fromAddr = key + QStringLiteral("@corp.com");
  m.to = QStringList{to};
  m.sentAt = sentAt;
  m.folder = folder;
  m.bodyHtml = QStringLiteral("<p style=\"color:#000000\">본문</p>");
  m.bodyText = QStringLiteral("본문 ") + subj;
  m.sizeBytes = 512;
  return m;
}

inline WindowIds prepareData(const QString& dir) {
  apppaths::setDataDirOverride(dir);
  AppSettings s;
  s.save(apppaths::settingsPath());
  MailDatabase db;
  QString err;
  db.open(apppaths::dbPath(), &err);
  AttachmentStore store(apppaths::attachmentsDir());
  MailImporter imp(db, store);
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  WindowIds ids;
  ids.info = imp.importMail(make("info", "참고 공지", "me@corp.com",
                                 now - 5000, "INBOX"), now).mailId;
  ids.now = imp.importMail(make("now", "지금 볼 메일", "me@corp.com",
                                now - 1000, "INBOX"), now).mailId;
  ids.sent = imp.importMail(make("sent", "보낸 보고",
                                 "박대리 <park@corp.com>", now - 2000,
                                 "Sent"), now).mailId;
  db.updateClassification(
      ids.now, Classification{Priority::Now, "회신 필요", "FPGA", true}, 1);
  db.updateClassification(
      ids.info, Classification{Priority::Info, "공지", "", true}, 1);
  db.updateClassification(
      ids.sent, Classification{Priority::Waiting, "검토 대기", "", true}, 1);
  db.close();
  return ids;
}

}  // namespace winfix
