#include "core/ContextBuilder.h"

#include <QFileInfo>

namespace contextx {

bool isLogFileName(const QString& path) {
  const QString s = QFileInfo(path).suffix().toLower();
  return s == QLatin1String("log") || s == QLatin1String("rpt") ||
         s == QLatin1String("jou");
}

QString compose(const QString& userText, const QVector<ContextBlock>& blocks,
                int maxTotalChars) {
  QString out = userText;
  int budget = maxTotalChars;
  for (const ContextBlock& b : blocks) {
    if (budget <= 0) {
      out += QStringLiteral("\n\n[첨부 생략: 컨텍스트 한도 초과]");
      break;
    }
    QString body = b.text;
    if (body.size() > budget) {
      body = body.left(budget) + QStringLiteral("\n... (이하 생략)");
    }
    budget -= body.size();
    out += QStringLiteral("\n\n[첨부: %1]\n%2").arg(b.label, body);
  }
  return out;
}

}  // namespace contextx
