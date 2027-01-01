#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#include "core/AttachmentPolicy.h"
#include "core/BackupAttach.h"
#include "core/BackupService.h"
#include "core/EmlWriter.h"
#include "core/TextUtil.h"

namespace {
// 실패 사유를 누적하되 요약이 무한정 길어지지 않게 앞쪽만 남긴다.
void addExportError(BackupReport* rep, const QString& why) {
  if (why.isEmpty() || rep->error.size() >= 240) {
    return;
  }
  if (!rep->error.isEmpty()) {
    rep->error += QStringLiteral("; ");
  }
  rep->error += why;
}
}  // namespace

QString BackupService::emlFileName(const MailDetail& d) {
  const qint64 sent = d.row.sentAt > 0 ? d.row.sentAt
                                       : QDateTime::currentMSecsSinceEpoch();
  const QString stamp =
      QDateTime::fromMSecsSinceEpoch(sent).toString(QStringLiteral("yyyyMMdd"));
  QString subj = textutil::sanitizeFileName(d.row.subject);
  if (subj.size() > 40) {
    subj = subj.left(40);
  }
  return QStringLiteral("%1_%2_%3.eml").arg(stamp).arg(d.row.id).arg(subj);
}

// 한 통을 내보내지 못해도 나머지 메일은 계속 내보내고, 실패 사유만 누적한다.
// 미백업 메일은 keyset 페이지로 끝까지 반복해 2,000건을 넘어도 모두
// 내보낸다. 실패한 메일은 backed_up=0으로 남아 다음 백업에서 재시도된다.
bool BackupService::exportPending(const QString& backupDir,
                                  QVector<qint64>* ids, BackupReport* rep) {
  const int batch = m_exportBatch > 0 ? m_exportBatch : 2000;
  const int total = m_db.countPendingBackupMails();
  int done = 0;
  qint64 afterSent = -1;
  qint64 afterId = -1;
  for (;;) {
    const QVector<MailRow> pending =
        m_db.pendingBackupMailsAfter(afterSent, afterId, batch);
    if (pending.isEmpty()) {
      break;
    }
    for (const MailRow& r : pending) {
      if (isCanceled()) {
        rep->canceled = true;
        return false;
      }
      afterSent = r.sentAt;
      afterId = r.id;
      ++done;
      if (m_progress && (done % 25 == 0 || done == total)) {
        m_progress(QStringLiteral("내보내는 중… %1 / %2통")
                       .arg(done)
                       .arg(total));
      }
      const MailDetail d = m_db.getMail(r.id);
      QString why;
      if (!exportOne(d, backupDir, rep, &why)) {
        ++rep->failed;
        addExportError(rep,
                       QStringLiteral("메일 #%1: %2").arg(r.id).arg(why));
        continue;
      }
      ids->append(r.id);
    }
    if (pending.size() < batch) {
      break;
    }
  }
  return true;
}

bool BackupService::exportOne(const MailDetail& d, const QString& backupDir,
                              BackupReport* rep, QString* why) {
  const qint64 sent = d.row.sentAt > 0 ? d.row.sentAt
                                       : QDateTime::currentMSecsSinceEpoch();
  const QString ym =
      QDateTime::fromMSecsSinceEpoch(sent).toString(QStringLiteral("yyyy/MM"));
  const QString mailDir =
      QDir(backupDir).filePath(QStringLiteral("mail/") + ym);
  const QString attDir =
      QDir(backupDir).filePath(QStringLiteral("attachments/") + ym);
  if (!QDir().mkpath(mailDir) || !QDir().mkpath(attDir)) {
    *why = QStringLiteral("백업 폴더를 만들 수 없습니다: %1").arg(backupDir);
    return false;
  }
  QVector<QByteArray> data;
  for (const AttachmentRow& a : d.attachments) {
    QByteArray bytes;
    if (!backupatt::loadForExport(m_store, a, &bytes, why)) {
      return false;
    }
    data.append(bytes);
    QString destName = QFileInfo(a.relPath).fileName();
    if (a.compressed && destName.endsWith(QStringLiteral(".gz"))) {
      destName.chop(3);
    }
    destName = safeAttachmentFileName(destName, a.sha256);
    const QString dest = QDir(attDir).filePath(destName);
    if (QFile::exists(dest)) {
      ++rep->reusedAttachments;
      continue;
    }
    QSaveFile out(dest);
    if (!out.open(QIODevice::WriteOnly) || out.write(bytes) != bytes.size() ||
        !out.commit()) {
      *why = QStringLiteral("백업 첨부 저장에 실패했습니다: %1")
                 .arg(destName);
      return false;
    }
    writeZoneIdentifier(dest);
    ++rep->exportedAttachments;
  }
  const QByteArray eml = EmlWriter::build(d, data);
  QSaveFile out(QDir(mailDir).filePath(emlFileName(d)));
  if (!out.open(QIODevice::WriteOnly)) {
    *why = QStringLiteral("백업 .eml 파일을 쓸 수 없습니다.");
    return false;
  }
  out.write(eml);
  if (!out.commit()) {
    *why = QStringLiteral("백업 .eml 저장에 실패했습니다.");
    return false;
  }
  ++rep->exportedMails;
  return true;
}
