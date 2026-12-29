#include <QRegularExpression>

#include "core/EmlParser.h"

namespace eml {

QString mimeExtension(const QString& mimeIn) {
  const QString m = mimeIn.trimmed().toLower();
  if (m == QStringLiteral("image/png")) return QStringLiteral(".png");
  if (m == QStringLiteral("image/jpeg")) return QStringLiteral(".jpg");
  if (m == QStringLiteral("image/gif")) return QStringLiteral(".gif");
  if (m == QStringLiteral("image/bmp")) return QStringLiteral(".bmp");
  if (m == QStringLiteral("image/webp")) return QStringLiteral(".webp");
  if (m == QStringLiteral("application/pdf")) return QStringLiteral(".pdf");
  if (m == QStringLiteral("text/plain")) return QStringLiteral(".txt");
  if (m == QStringLiteral("text/html")) return QStringLiteral(".html");
  if (m == QStringLiteral("application/zip")) return QStringLiteral(".zip");
  if (m == QStringLiteral("message/rfc822")) return QStringLiteral(".eml");
  if (m.endsWith(QStringLiteral("spreadsheetml.sheet"))) {
    return QStringLiteral(".xlsx");
  }
  if (m.endsWith(QStringLiteral("presentationml.presentation"))) {
    return QStringLiteral(".pptx");
  }
  if (m.endsWith(QStringLiteral("wordprocessingml.document"))) {
    return QStringLiteral(".docx");
  }
  return QStringLiteral(".bin");
}

QList<QByteArray> splitMultipart(const QByteArray& body,
                                 const QString& boundary) {
  const QByteArray b = "--" + boundary.toUtf8();
  QVector<int> marks;
  QVector<bool> closing;
  int pos = 0;
  while (pos < body.size()) {
    const int idx = int(body.indexOf(b, pos));
    if (idx < 0) {
      break;
    }
    const bool lineStart = idx == 0 || body.at(idx - 1) == '\n';
    if (!lineStart) {
      pos = idx + 1;
      continue;
    }
    const int after = idx + int(b.size());
    const bool isClose = body.mid(after, 2) == "--";
    marks.append(idx);
    closing.append(isClose);
    if (isClose) {
      break;
    }
    pos = after;
  }
  QList<QByteArray> parts;
  for (int i = 0; i + 1 < marks.size(); ++i) {
    if (closing.at(i)) {
      break;
    }
    const int lineEnd = int(body.indexOf('\n', marks.at(i)));
    if (lineEnd < 0) {
      break;
    }
    const int start = lineEnd + 1;
    int end = marks.at(i + 1);
    const bool crlf = end - 2 >= start && body.at(end - 2) == '\r' &&
                      body.at(end - 1) == '\n';
    if (crlf) {
      end -= 2;
    } else if (end - 1 >= start && body.at(end - 1) == '\n') {
      end -= 1;
    }
    if (end > start) {
      parts.append(body.mid(start, end - start));
    }
  }
  return parts;
}

}  // namespace eml
