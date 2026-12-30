#pragma once

#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>

namespace backupfix {

inline void writeFile(const QString& path, const QByteArray& data,
                      qint64 mtimeMs) {
  QDir().mkpath(QFileInfo(path).absolutePath());
  QFile f(path);
  if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    return;
  }
  f.write(data);
  f.flush();
  f.setFileTime(QDateTime::fromMSecsSinceEpoch(mtimeMs),
                QFileDevice::FileModificationTime);
  f.close();
}

inline int countFiles(const QString& dir, const QString& filter = QString()) {
  int n = 0;
  QDirIterator it(dir, QDir::Files, QDirIterator::Subdirectories);
  while (it.hasNext()) {
    const QString p = it.next();
    if (filter.isEmpty() || p.endsWith(filter)) {
      ++n;
    }
  }
  return n;
}

inline QString exePath() {
#ifdef Q_OS_WIN
  const QString base = QString::fromLocal8Bit(SOL_BINARY_DIR);
  if (QFile::exists(base + "/Release/sol-mail.exe")) {
    return base + "/Release/sol-mail.exe";
  }
  return base + "/sol-mail.exe";
#else
  return QString::fromLocal8Bit(SOL_BINARY_DIR) + "/sol-mail";
#endif
}

}  // namespace backupfix
