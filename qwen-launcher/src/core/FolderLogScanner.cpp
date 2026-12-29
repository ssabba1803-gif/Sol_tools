#include "core/FolderLogScanner.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <algorithm>
#include <vector>

#include "core/LogExtractor.h"

namespace logx {

namespace {

bool isLogFile(const QString& path) {
  const QString suffix = QFileInfo(path).suffix().toLower();
  return suffix == QLatin1String("log") || suffix == QLatin1String("rpt") ||
         suffix == QLatin1String("jou");
}

struct Entry {
  QString rel;
  LogExcerpt ex;
};

}  // namespace

FolderScanResult scanFolder(const QString& dir, int maxFiles, int maxChars) {
  FolderScanResult out;
  out.folder = QDir::cleanPath(dir);
  const QFileInfo fi(out.folder);
  if (!fi.exists() || !fi.isDir()) {
    out.error = QStringLiteral("폴더를 찾을 수 없습니다: %1").arg(dir);
    return out;
  }
  out.exists = true;
  std::vector<Entry> entries;
  QDirIterator it(out.folder, QDir::Files | QDir::Readable,
                  QDirIterator::Subdirectories);
  while (it.hasNext()) {
    const QString path = it.next();
    if (!isLogFile(path)) {
      continue;
    }
    if (out.filesScanned >= maxFiles) {
      break;
    }
    ++out.filesScanned;
    LogExcerpt ex = extractFile(path, 40, 3200);
    if (ex.hits <= 0) {
      continue;
    }
    ++out.filesWithErrors;
    out.totalHits += ex.hits;
    const QString rel = QDir(out.folder).relativeFilePath(path);
    entries.push_back({rel, ex});
  }
  std::sort(entries.begin(), entries.end(),
            [](const Entry& a, const Entry& b) {
              return a.ex.hits > b.ex.hits;
            });
  QString report;
  report += QStringLiteral("로그 스캔: %1\n파일 %2개 · 에러 파일 %3개 · "
                           "에러 줄 %4건\n\n")
                .arg(out.folder)
                .arg(out.filesScanned)
                .arg(out.filesWithErrors)
                .arg(out.totalHits);
  for (const Entry& e : entries) {
    if (report.size() >= maxChars) {
      report += QStringLiteral("... (전체 생략)\n");
      break;
    }
    report += QStringLiteral("### %1\n%2\n").arg(e.rel, e.ex.text);
  }
  if (out.filesWithErrors == 0) {
    report += QStringLiteral("에러/치명적 경고가 있는 로그를 찾지 못했습니다.");
  }
  out.report = report;
  return out;
}

}  // namespace logx
