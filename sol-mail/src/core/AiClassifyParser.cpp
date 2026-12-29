#include "core/AiClassifyParser.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

namespace aiparse {
namespace {

QString stripFences(const QString& content) {
  const int fence = int(content.indexOf(QStringLiteral("```")));
  if (fence < 0) {
    return content;
  }
  int start = fence + 3;
  const int lineEnd = int(content.indexOf(QLatin1Char('\n'), start));
  if (lineEnd > 0 && lineEnd - start <= 12) {
    start = lineEnd + 1;
  }
  const int close = int(content.indexOf(QStringLiteral("```"), start));
  return close > start ? content.mid(start, close - start) : content.mid(start);
}

QJsonObject parseObject(const QString& content) {
  const QString body = stripFences(content);
  const QString jsonText = extractJsonObject(body);
  if (jsonText.isEmpty()) {
    return QJsonObject();
  }
  const QJsonDocument doc = QJsonDocument::fromJson(jsonText.toUtf8());
  return doc.isObject() ? doc.object() : QJsonObject();
}

}  // namespace

QString extractJsonObject(const QString& content) {
  const int start = int(content.indexOf(QLatin1Char('{')));
  if (start < 0) {
    return QString();
  }
  int depth = 0;
  bool inString = false;
  bool escape = false;
  for (int i = start; i < content.size(); ++i) {
    const QChar c = content.at(i);
    if (escape) {
      escape = false;
      continue;
    }
    if (c == QLatin1Char('\\') && inString) {
      escape = true;
      continue;
    }
    if (c == QLatin1Char('"')) {
      inString = !inString;
      continue;
    }
    if (inString) {
      continue;
    }
    if (c == QLatin1Char('{')) {
      ++depth;
    } else if (c == QLatin1Char('}')) {
      --depth;
      if (depth == 0) {
        return content.mid(start, i - start + 1);
      }
    }
  }
  return QString();
}

Priority priorityFromWire(const QString& value) {
  const QString v = value.trimmed().toLower();
  if (v == QStringLiteral("0") || v == QStringLiteral("now") ||
      v == QStringLiteral("urgent") || v == QStringLiteral("high") ||
      v == QStringLiteral("red") || v == QStringLiteral("🔴") ||
      v.contains(QStringLiteral("지금"))) {
    return Priority::Now;
  }
  if (v == QStringLiteral("1") || v == QStringLiteral("waiting") ||
      v == QStringLiteral("wait") || v == QStringLiteral("medium") ||
      v == QStringLiteral("yellow") || v == QStringLiteral("🟡") ||
      v.contains(QStringLiteral("대기"))) {
    return Priority::Waiting;
  }
  if (v == QStringLiteral("2") || v == QStringLiteral("info") ||
      v == QStringLiteral("notice") || v == QStringLiteral("low") ||
      v == QStringLiteral("gray") || v == QStringLiteral("⚪") ||
      v == QStringLiteral("white") || v.contains(QStringLiteral("참고")) ||
      v.contains(QStringLiteral("공지"))) {
    return Priority::Info;
  }
  return Priority::Unknown;
}

Classification parseClassification(const QString& content) {
  Classification c;
  const QJsonObject obj = parseObject(content);
  if (obj.isEmpty()) {
    c.valid = false;
    c.priority = Priority::Unknown;
    const QString first =
        content.trimmed().section(QLatin1Char('\n'), 0, 0).trimmed();
    c.summary = first.left(80);
    return c;
  }
  c.priority = priorityFromWire(obj.value(QStringLiteral("priority"))
                                    .toVariant()
                                    .toString());
  c.summary =
      obj.value(QStringLiteral("summary")).toString().trimmed().left(160);
  QString tag = obj.value(QStringLiteral("project")).toString().trimmed();
  if (tag.isEmpty()) {
    tag = obj.value(QStringLiteral("project_tag")).toString().trimmed();
  }
  if (tag.isEmpty()) {
    tag = obj.value(QStringLiteral("tag")).toString().trimmed();
  }
  c.projectTag = tag.left(40);
  c.valid = c.priority != Priority::Unknown;
  return c;
}

AiSearchIntent parseSearchIntent(const QString& content) {
  AiSearchIntent intent;
  const QJsonObject obj = parseObject(content);
  if (obj.isEmpty()) {
    return intent;
  }
  const QJsonArray keys = obj.value(QStringLiteral("keywords")).toArray();
  for (const QJsonValue& v : keys) {
    const QString k = v.toString().trimmed();
    if (!k.isEmpty()) {
      intent.keywords.append(k);
    }
  }
  intent.from = obj.value(QStringLiteral("from")).toString().trimmed();
  intent.after = obj.value(QStringLiteral("after")).toString().trimmed();
  intent.before = obj.value(QStringLiteral("before")).toString().trimmed();
  intent.explain = obj.value(QStringLiteral("explain")).toString().trimmed();
  intent.valid = !intent.keywords.isEmpty() || !intent.from.isEmpty() ||
                 !intent.after.isEmpty() || !intent.before.isEmpty();
  return intent;
}

}  // namespace aiparse
