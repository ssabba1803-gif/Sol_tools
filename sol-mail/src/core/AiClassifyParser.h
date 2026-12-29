#pragma once

#include <QString>
#include <QStringList>

#include "core/MailTypes.h"

struct AiSearchIntent {
  QStringList keywords;
  QString from;
  QString after;
  QString before;
  QString explain;
  bool valid = false;
};

namespace aiparse {

QString extractJsonObject(const QString& content);
Classification parseClassification(const QString& content);
AiSearchIntent parseSearchIntent(const QString& content);
Priority priorityFromWire(const QString& value);

}  // namespace aiparse
