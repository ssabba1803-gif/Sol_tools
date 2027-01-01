#pragma once

#include <QByteArray>
#include <QMetaType>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QtGlobal>

enum class Priority : int { Unknown = -1, Now = 0, Waiting = 1, Info = 2 };

struct RawAttachment {
  QString name;
  QString mime;
  QByteArray data;
  QString contentId;
  bool inlineDisp = false;
};

struct RawMail {
  QString sourceKey;
  QString messageId;
  QString subject;
  QString fromName;
  QString fromAddr;
  QStringList to;
  QStringList cc;
  qint64 sentAt = 0;
  QString bodyHtml;
  QString bodyText;
  qint64 sizeBytes = 0;
  QString folder;
  QString entryId;
  QVector<RawAttachment> attachments;
};

struct AttachmentRow {
  qint64 id = 0;
  qint64 mailId = 0;
  QString sha256;
  QString name;
  QString mime;
  qint64 sizeBytes = 0;
  QString relPath;
  QString contentId;
  bool isInline = false;
  bool compressed = false;
};

struct MailRow {
  qint64 id = 0;
  QString messageId;
  QString subject;
  QString fromName;
  QString fromAddr;
  QString toAddrs;
  QString ccAddrs;
  qint64 sentAt = 0;
  qint64 sizeBytes = 0;
  bool hasAttach = false;
  Priority priority = Priority::Unknown;
  QString aiSummary;
  QString projectTag;
  int aiState = 0;
  bool pinned = false;
  bool isRead = false;
  bool flagged = false;
  QString folder;
  QString sourceKey;
  QString entryId;
};

struct MailDetail {
  MailRow row;
  QString bodyHtml;
  QString bodyText;
  QVector<AttachmentRow> attachments;
};

struct Classification {
  Priority priority = Priority::Unknown;
  QString summary;
  QString projectTag;
  bool valid = false;
};
Q_DECLARE_METATYPE(Classification)

struct MailQuery {
  QString text;
  QString from;
  QString to;
  QString folder;              // "INBOX" | "Sent" | folder path | empty
  QVector<qint64> onlyIds;     // cleanup candidates etc. (empty = all)
  bool hasAttach = false;
  bool flaggedOnly = false;
  bool unreadOnly = false;
  int priority = -2;           // -2 = all, else 0/1/2
  qint64 afterMs = 0;          // sent_at >= afterMs (0 = no bound)
  qint64 beforeMs = 0;         // sent_at < beforeMs (0 = no bound)
  int limit = 300;
};

struct CleanupCandidate {
  qint64 id = 0;
  QString kind;
  QString title;
  QString detail;
  QVector<qint64> mailIds;
  QString sha256;
  qint64 bytes = 0;
  QString action;  // "delete" | "compress"
  QString status;  // "pending" | "applied" | "dismissed"
  qint64 createdAt = 0;
};

enum class ListMode : int { ByDate = 0, ByPriority = 1, BySender = 2 };

inline ListMode listModeFromKey(const QString& key) {
  if (key == QStringLiteral("date")) { return ListMode::ByDate; }
  if (key == QStringLiteral("sender")) { return ListMode::BySender; }
  return ListMode::ByPriority;
}

inline QString listModeKey(ListMode mode) {
  if (mode == ListMode::ByDate) { return QStringLiteral("date"); }
  if (mode == ListMode::BySender) { return QStringLiteral("sender"); }
  return QStringLiteral("ai");
}
