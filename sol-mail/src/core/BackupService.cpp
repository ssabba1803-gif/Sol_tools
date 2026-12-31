#include "core/BackupService.h"

#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>

#include "core/AppPaths.h"
#include "core/MailImporter.h"
#include "core/MailSourceFactory.h"

QString BackupReport::summary() const {
  if (canceled) {
    return QStringLiteral(
               "backup canceled: imported=%1 skipped=%2 exported=%3 "
               "실패 %4통")
        .arg(imported)
        .arg(duplicates)
        .arg(exportedMails)
        .arg(failed);
  }
  if (!ok) {
    const QString why =
        failed > 0 ? QStringLiteral("실패 %1통 — %2").arg(failed).arg(error)
                    : error;
    return QStringLiteral("backup failed: %1").arg(why);
  }
  return QStringLiteral(
             "backup ok: imported=%1 skipped=%2 exported=%3 "
             "attachments_new=%4 attachments_reused=%5 snapshot=%6 "
             "last_backup_at=%7 ms=%8")
      .arg(imported)
      .arg(duplicates)
      .arg(exportedMails)
      .arg(exportedAttachments)
      .arg(reusedAttachments)
      .arg(snapshotPath)
      .arg(lastBackupAt)
      .arg(durationMs);
}

BackupService::BackupService(MailDatabase& db, const AppSettings& settings,
                             const QString& dataDir)
    : m_db(db),
      m_settings(settings),
      m_store(QDir(dataDir).filePath(QStringLiteral("attachments"))) {}

BackupReport BackupService::runBackupNow(qint64 nowMs) {
  BackupReport rep;
  QElapsedTimer timer;
  timer.start();
  const qint64 now = nowMs > 0 ? nowMs : QDateTime::currentMSecsSinceEpoch();
  QString backupDir = m_settings.backupDir.trimmed();
  if (backupDir.isEmpty()) {
    backupDir = apppaths::defaultBackupDir();
  }
  cleanupStaleSnapshotTemps(backupDir, now);
  const FolderPolicy policy = folderPolicyFromSettings(m_settings);
  std::unique_ptr<IMailSource> source = createMailSource(m_settings);
  source->setProgress(m_progress);
  const qint64 last = m_db.meta(QStringLiteral("last_backup_at")).toLongLong();
  const qint64 since = last > 0 ? last : 0;
  FetchResult fetched = source->fetchSince(since, policy);
  if (!fetched.ok()) {
    rep.error = fetched.error;
    return rep;
  }
  rep.fetched = int(fetched.mails.size());
  if (!importFetched(fetched.mails, now, &rep)) {
    rep.durationMs = timer.elapsed();
    return rep;
  }
  QVector<qint64> ids;
  if (!exportPending(backupDir, &ids, &rep)) {
    rep.durationMs = timer.elapsed();
    return rep;
  }
  if (!ids.isEmpty()) {
    m_db.begin();
    m_db.markBackedUp(ids, now);
    m_db.commit();
  }
  if (rep.failed > 0 || ids.isEmpty()) {
    // 실패한 메일은 source key가 없어 다음 백업에서 다시 받아야 하므로
    // last_backup_at을 앞으로 당기지 않는다(성공분만 backed_up=1).
    m_db.setMeta(QStringLiteral("last_backup_at"),
                 QString::number(rep.failed > 0 ? last : now));
  }
  if (m_progress) {
    m_progress(QStringLiteral("스냅샷 저장 중…"));
  }
  QString snapPath;
  QString err;
  if (!writeSnapshot(backupDir, &snapPath, &err)) {
    rep.error = err;
    rep.durationMs = timer.elapsed();
    return rep;
  }
  rep.snapshotPath = snapPath;
  rep.ok = rep.failed == 0;
  if (rep.failed > 0 && rep.error.isEmpty()) {
    rep.error = QStringLiteral("가져오지 못한 메일이 있습니다.");
  }
  rep.lastBackupAt = rep.ok ? now : last;
  rep.durationMs = timer.elapsed();
  return rep;
}
