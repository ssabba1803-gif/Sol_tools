#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cstdio>
#endif

#include "core/BackupService.h"
#include "core/ErrorUtil.h"

namespace {
constexpr qint64 kStaleTmpMs = 60 * 60 * 1000;

// tmp 파일을 dest로 한 번에 교체한다(중간에 스냅샷이 없는 크래시 창 없음).
bool replaceFileAtomic(const QString& tmp, const QString& dest) {
#ifdef Q_OS_WIN
  const auto* from = reinterpret_cast<LPCWSTR>(tmp.utf16());
  const auto* to = reinterpret_cast<LPCWSTR>(dest.utf16());
  const DWORD flags = MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH;
  return MoveFileExW(from, to, flags) != 0;
#else
  const QByteArray from = QFile::encodeName(tmp);
  const QByteArray to = QFile::encodeName(dest);
  return std::rename(from.constData(), to.constData()) == 0;
#endif
}
}  // namespace

int BackupService::cleanupStaleSnapshotTemps(const QString& backupDir,
                                             qint64 nowMs) {
  QDir d(QDir(backupDir).filePath(QStringLiteral("db")));
  const QStringList stale = d.entryList(
      QStringList{QStringLiteral("sol-mail-snapshot.sqlite.tmp-*")},
      QDir::Files);
  const qint64 now = nowMs > 0 ? nowMs : QDateTime::currentMSecsSinceEpoch();
  int removed = 0;
  for (const QString& name : stale) {
    const QFileInfo fi(d.filePath(name));
    const qint64 age = now - fi.lastModified().toMSecsSinceEpoch();
    if (age < kStaleTmpMs) {
      continue;
    }
    if (QFile::remove(fi.absoluteFilePath())) {
      ++removed;
    }
  }
  return removed;
}

bool BackupService::writeSnapshot(const QString& backupDir,
                                  QString* snapshotPath, QString* err) {
  const QString dbDir = QDir(backupDir).filePath(QStringLiteral("db"));
  if (!QDir().mkpath(dbDir)) {
    setErrText(err, QStringLiteral("백업 DB 폴더를 만들 수 없습니다."));
    return false;
  }
  const QString snapshot =
      QDir(dbDir).filePath(QStringLiteral("sol-mail-snapshot.sqlite"));
  const QString tmp =
      snapshot + QStringLiteral(".tmp-%1-").arg(
                     QCoreApplication::applicationPid()) +
      QString::number(QDateTime::currentMSecsSinceEpoch());
  QString vacuumErr;
  if (!m_db.vacuumInto(tmp, &vacuumErr)) {
    QFile::remove(tmp);
    setErrText(err, QStringLiteral("DB 스냅샷 실패: %1").arg(vacuumErr));
    return false;
  }
  if (!replaceFileAtomic(tmp, snapshot)) {
    QFile::remove(tmp);
    setErrText(err, QStringLiteral("DB 스냅샷 파일을 옮기지 못했습니다."));
    return false;
  }
  if (snapshotPath) {
    *snapshotPath = snapshot;
  }
  return true;
}
