#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#include "core/AttachmentPolicy.h"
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
// 성공한 메일 ID만 ids에 담겨 호출자가 backed_up=1로 표시한다.
bool BackupService::exportPending(const QString& backupDir,
                                  QVector<qint64>* ids, BackupReport* rep) {
  const QVector<MailRow> pending = m_db.pendingBackupMails(2000);
  int done = 0;
  for (const MailRow& r : pending) {
    if (isCanceled()) {
      rep->canceled = true;
      return false;
    }
    ++done;
    if (m_progress && (done % 25 == 0 || done == pending.size())) {
      m_progress(QStringLiteral("내보내는 중… %1 / %2통")
                     .arg(done)
                     .arg(pending.size()));
    }
    const MailDetail d = m_db.getMail(r.id);
    QString why;
    if (!exportOne(d, backupDir, rep, &why)) {
      ++rep->failed;
      addExportError(rep, QStringLiteral("메일 #%1: %2").arg(r.id).arg(why));
      continue;
    }
    ids->append(r.id);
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
    QFile f(m_store.absolutePath(a.relPath));
    const bool opened = f.open(QIODevice::ReadOnly);
    if (a.relPath.isEmpty() || !opened) {
      *why = QStringLiteral("백업 중 첨부 파일을 읽지 못했습니다: %1")
                 .arg(a.name);
      return false;
    }
    const QByteArray raw = f.readAll();
    const QByteArray bytes = a.compressed ? qUncompress(raw) : raw;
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
