#pragma once

#include <QString>

struct FolderScanResult {
  bool exists = false;
  QString folder;
  int filesScanned = 0;
  int filesWithErrors = 0;
  int totalHits = 0;
  QString report;
  QString error;
};

namespace logx {

FolderScanResult scanFolder(const QString& dir, int maxFiles = 200,
                            int maxChars = 9000);

}  // namespace logx
