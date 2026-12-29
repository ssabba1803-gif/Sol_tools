#include "core/LogExtractor.h"

#include <QFile>
#include <QFileInfo>

namespace logx {

namespace {
const char* const kPatterns[] = {
    "ERROR", "CRITICAL WARNING", "FATAL", "*E,",
    "Error-", "Syntax error", "Undefined", "Multiple drivers"};
}  // namespace

bool isErrorLine(const QString& line) {
  for (const char* pat : kPatterns) {
    if (line.contains(QLatin1String(pat))) {
      return true;
    }
  }
  return false;
}

bool isErrorLine(const QByteArray& line) {
  for (const char* pat : kPatterns) {
    if (line.contains(pat)) {
      return true;
    }
  }
  return false;
}

QString shortName(const QString& path) {
  const QString name = QFileInfo(path).fileName();
  return name.isEmpty() ? path : name;
}

LogExcerpt extractFile(const QString& path, int maxHits, int maxChars) {
  LogExcerpt out;
  out.file = path;
  QFile f(path);
  if (!f.exists()) {
    out.text = QStringLiteral("파일을 찾을 수 없습니다: %1").arg(path);
    return out;
  }
  if (!f.open(QIODevice::ReadOnly)) {
    out.text = QStringLiteral("파일을 읽을 수 없습니다: %1").arg(path);
    return out;
  }
  out.exists = true;
  out.text = buildExcerptStream(f, shortName(path), maxHits, maxChars,
                                &out.totalLines, &out.hits);
  return out;
}

LogExcerpt extractText(const QString& text, int maxHits, int maxChars) {
  LogExcerpt out;
  out.file = QStringLiteral("출력");
  out.exists = true;
  const QByteArray data = text.toUtf8();
  out.text = buildExcerpt(data, out.file, maxHits, maxChars,
                          &out.totalLines, &out.hits);
  return out;
}

}  // namespace logx
