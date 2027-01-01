#pragma once

#include <QString>

namespace textutil {

QString decodeEntities(const QString& in);
QString htmlToPlainText(const QString& html);
QString plainToHtml(const QString& text);
QString normalizeSubject(const QString& subject);
QString excerpt(const QString& text, int maxLen);
// Drops bidi control characters (U+202A..U+202E incl. RLO, U+2066..U+2069,
// U+200E, U+200F, U+061C) so an attachment name cannot visually spoof its
// real extension.
QString stripBidiControls(const QString& name);
QString sanitizeFileName(const QString& name);
QString humanSize(qint64 bytes);
QString oneLine(QString text);

}  // namespace textutil
