#include "core/BackupService.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>

#include "core/AppPaths.h"
#include "core/MailImporter.h"
#include "core/MailSourceFactory.h"

QString BackupReport::summary() const {
  if (!ok) {
    return QStringLiteral("backup failed: %1").arg(error);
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
  MailImporter importer(m_db, m_store);
  int imported = 0;
  for (const RawMail& raw : fetched.mails) {
    ++imported;
    if (m_progress && (imported % 25 == 0 ||
                       imported == fetched.mails.size())) {
      m_progress(QStringLiteral("백업 중… %1 / %2통")
                     .arg(imported)
                     .arg(fetched.mails.size()));
    }
    const ImportStats st = importer.importMail(raw, now);
    if (st.duplicate) {
      ++rep.duplicates;
      continue;
    }
    if (st.mailId > 0) {
      ++rep.imported;
    }
  }
  const QVector<MailRow> pending = m_db.pendingBackupMails(2000);
  QVector<qint64> ids;
  int exported = 0;
  for (const MailRow& r : pending) {
    ++exported;
    if (m_progress && (exported % 25 == 0 || exported == pending.size())) {
      m_progress(QStringLiteral("내보내는 중… %1 / %2통")
                     .arg(exported)
                     .arg(pending.size()));
    }
    const MailDetail d = m_db.getMail(r.id);
    if (!exportOne(d, backupDir, &rep)) {
      return rep;
    }
    ids.append(r.id);
  }
  if (!ids.isEmpty()) {
    m_db.begin();
    m_db.markBackedUp(ids, now);
    m_db.commit();
  } else {
    m_db.setMeta(QStringLiteral("last_backup_at"), QString::number(now));
  }
  if (m_progress) {
    m_progress(QStringLiteral("스냅샷 저장 중…"));
  }
  const QString dbDir = QDir(backupDir).filePath(QStringLiteral("db"));
  if (!QDir().mkpath(dbDir)) {
    rep.error = QStringLiteral("백업 DB 폴더를 만들 수 없습니다.");
    return rep;
  }
  const QString snapshot =
      QDir(dbDir).filePath(QStringLiteral("sol-mail-snapshot.sqlite"));
  const QString tmp =
      snapshot + QStringLiteral(".tmp-%1")
                     .arg(QCoreApplication::applicationPid());
  QString err;
  if (!m_db.vacuumInto(tmp, &err)) {
    rep.error = QStringLiteral("DB 스냅샷 실패: %1").arg(err);
    return rep;
  }
  const QString bak = snapshot + QStringLiteral(".bak");
  const bool hadOld = QFile::exists(snapshot);
  if (hadOld) {
    QFile::remove(bak);
  }
  if (hadOld && !QFile::rename(snapshot, bak)) {
    QFile::remove(tmp);
    rep.error = QStringLiteral("기존 DB 스냅샷을 보관하지 못했습니다.");
    return rep;
  }
  const bool moved = QFile::rename(tmp, snapshot);
  if (!moved && hadOld) {
    QFile::rename(bak, snapshot);
  }
  if (!moved) {
    QFile::remove(tmp);
    rep.error = QStringLiteral("DB 스냅샷 파일을 옮기지 못했습니다.");
    return rep;
  }
  if (hadOld) {
    QFile::remove(bak);
  }
  rep.snapshotPath = snapshot;
  rep.lastBackupAt = now;
  rep.ok = true;
  rep.durationMs = timer.elapsed();
  return rep;
}
