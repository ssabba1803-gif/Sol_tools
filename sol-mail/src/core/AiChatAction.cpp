#include "core/AiChatAction.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

#include "core/AiClassifyParser.h"

namespace aichat {
namespace {

QString textField(const QJsonObject& obj, const QStringList& keys) {
  for (const QString& k : keys) {
    const QString v = obj.value(k).toString().trimmed();
    if (!v.isEmpty()) {
      return v;
    }
  }
  return QString();
}

QString argFrom(const QJsonObject& obj) {
  const QString direct = textField(
      obj, {QStringLiteral("arg"), QStringLiteral("query"),
            QStringLiteral("phrase"), QStringLiteral("command"),
            QStringLiteral("value"), QStringLiteral("text")});
  if (!direct.isEmpty()) {
    return direct;
  }
  const QJsonValue args = obj.value(QStringLiteral("args"));
  if (args.isString()) {
    return args.toString().trimmed();
  }
  if (args.isObject()) {
    return argFrom(args.toObject());
  }
  return QString();
}

void fillFromObject(const QJsonObject& obj, AiChatAction* out) {
  const QString name = textField(
      obj, {QStringLiteral("name"), QStringLiteral("type"),
            QStringLiteral("action")});
  if (name.isEmpty()) {
    return;
  }
  *out = makeAction(name, argFrom(obj));
}

AiChatAction actionFrom(const QJsonValue& v) {
  if (v.isString()) {
    return makeAction(v.toString(), QString());
  }
  if (v.isObject()) {
    AiChatAction a;
    fillFromObject(v.toObject(), &a);
    return a;
  }
  return AiChatAction();
}

}  // namespace

const QStringList& allowedActions() {
  static const QStringList list{
      QStringLiteral("flag"),       QStringLiteral("unflag"),
      QStringLiteral("mark_read"),  QStringLiteral("mark_unread"),
      QStringLiteral("search"),     QStringLiteral("reschedule_backup"),
      QStringLiteral("reclassify"), QStringLiteral("suggest_cleanup")};
  return list;
}

bool isAllowed(const QString& name) {
  return allowedActions().contains(name.trimmed());
}

AiChatAction makeAction(const QString& nameIn, const QString& argIn) {
  AiChatAction a;
  const QString name = nameIn.trimmed().toLower();
  const QString arg = argIn.trimmed();
  if (name.isEmpty()) {
    return a;
  }
  a.valid = true;
  a.name = name;
  a.arg = arg;
  a.blockReason = blockReason(name, arg);
  a.allowed = a.blockReason.isEmpty();
  a.confirmText = a.allowed ? confirmText(name, arg) : QString();
  return a;
}

AiChatReply parseReply(const QString& content) {
  AiChatReply r;
  const QString trimmed = content.trimmed();
  const QString jsonText = aiparse::extractJsonObject(trimmed);
  const QJsonDocument doc = QJsonDocument::fromJson(jsonText.toUtf8());
  if (jsonText.isEmpty() || !doc.isObject()) {
    r.text = trimmed;
    return r;
  }
  const QJsonObject obj = doc.object();
  r.valid = true;
  r.text = textField(obj, {QStringLiteral("reply"), QStringLiteral("answer"),
                           QStringLiteral("message"),
                           QStringLiteral("text")});
  r.action = actionFrom(obj.value(QStringLiteral("action")));
  if (r.text.isEmpty() && !r.action.valid) {
    r.text = trimmed;
  }
  return r;
}

}  // namespace aichat
