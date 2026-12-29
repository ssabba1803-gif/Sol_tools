#pragma once

#include <QString>
#include <QVector>

struct ContextBlock {
  QString label;
  QString text;
};

namespace contextx {

bool isLogFileName(const QString& path);
QString compose(const QString& userText, const QVector<ContextBlock>& blocks,
                int maxTotalChars = 18000);

}  // namespace contextx
