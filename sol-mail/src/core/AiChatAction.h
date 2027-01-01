#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

// v1.5 AI chat structured command. Only the allowlisted local actions can
// ever become executable; everything else (send / delete / shell ...) is
// parsed so the panel can explain why it is blocked, and stays unexecutable.
struct AiChatAction {
  QString name;
  QString arg;
  bool valid = false;      // an action object was present in the reply
  bool allowed = false;    // allowlist passed and arg usable
  QString blockReason;     // why it may not run
  QString confirmText;     // shown in the [실행]/[취소] confirmation card
  // Mail IDs pinned when the card was built; display and execution both use
  // this snapshot so a later selection change cannot hit another mail.
  QVector<qint64> targetIds;
};

struct AiChatReply {
  QString text;
  AiChatAction action;
  bool valid = false;      // reply JSON parsed (false: plain text fallback)
};

namespace aichat {

const QStringList& allowedActions();
bool isAllowed(const QString& name);
AiChatAction makeAction(const QString& name, const QString& arg);
QString confirmText(const QString& name, const QString& arg);
QString blockReason(const QString& name, const QString& arg);
bool isMailAction(const QString& name);
QString scopeNote(const QString& name);
AiChatReply parseReply(const QString& content);
// Local fallback when Qwen is not configured: "검색 키워드" / "찾기 키워드".
AiChatAction localSearchAction(const QString& userText);

}  // namespace aichat
