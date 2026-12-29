#pragma once

#include <QString>

namespace textutil {

QString decodeEntities(const QString& in);
QString htmlToPlainText(const QString& html);
QString plainToHtml(const QString& text);
QString normalizeSubject(const QString& subject);
QString excerpt(const QString& text, int maxLen);
QString sanitizeFileName(const QString& name);
QString humanSize(qint64 bytes);
QString oneLine(QString text);

}  // namespace textutil
