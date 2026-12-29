#include "SmokeUtil.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <iostream>

#include "SampleMails.h"
#include "core/AppPaths.h"
#include "core/AppSettings.h"
#include "core/BackupService.h"
#include "core/MailDatabase.h"

namespace smokeutil {

QStringList g_qtWarnings;

void messageHandlerProxy(QtMsgType type, const QMessageLogContext& ctx,
                         const QString& msg);

void installHandler() {
  qInstallMessageHandler(messageHandlerProxy);
}

void messageHandlerProxy(QtMsgType type, const QMessageLogContext& ctx,
                         const QString& msg) {
  Q_UNUSED(ctx);
  if (type == QtWarningMsg || type == QtCriticalMsg || type == QtFatalMsg) {
    g_qtWarnings.append(msg);
    std::cerr << "QT WARNING: " << msg.toStdString() << "\n";
  }
}

void writeFile(const QString& path, const QByteArray& data) {
  QDir().mkpath(QFileInfo(path).absolutePath());
  QFile f(path);
  if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    return;
  }
  f.write(data);
  f.close();
}

qint64 prepareSamples(const QString& emlFolder) {
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  const qint64 hour = 3600 * 1000;
  writeFile(emlFolder + "/important.eml", sample::emlImportant(now - hour));
  writeFile(emlFolder + "/waiting.eml", sample::emlWaiting(now - 4 * hour));
  writeFile(emlFolder + "/Sent/sent.eml", sample::emlSent(now - 26 * hour));
  writeFile(emlFolder + "/notice.eml", sample::emlNotice(now - 50 * hour));
  writeFile(emlFolder + "/followup.eml",
            sample::emlFollowUp(now - 12LL * 24 * hour));
  QFile imp(emlFolder + "/important.eml");
  if (imp.open(QIODevice::ReadWrite)) {
    imp.setFileTime(QDateTime::fromMSecsSinceEpoch(now - 60000),
                    QFileDevice::FileModificationTime);
  }
  return now;
}

namespace {
void classifyRow(MailDatabase* db, const MailRow& r, qint64* idImportant) {
  const QString s = r.subject;
  if (s.contains(QStringLiteral("타이밍 에러"))) {
    *idImportant = r.id;
    db->updateClassification(
        r.id,
        Classification{Priority::Now,
                       QStringLiteral("타이밍 위반 파형 확인 — 금요일까지 회신"),
                       QStringLiteral("FPGA-Timing"), true},
        1);
    return;
  }
  if (s.contains(QStringLiteral("회의 자료"))) {
    db->updateClassification(
        r.id,
        Classification{Priority::Waiting,
                       QStringLiteral("회의 자료 검토 후 금요일 회신"),
                       QStringLiteral("주간회의"), true},
        1);
    return;
  }
  if (s.contains(QStringLiteral("점검 안내"))) {
    db->updateClassification(
        r.id,
        Classification{Priority::Info,
                       QStringLiteral("12/31 22~24시 메일 서비스 점검"),
                       QString(), true},
        1);
    return;
  }
  if (s.contains(QStringLiteral("주간 보고"))) {
    db->updateClassification(
        r.id,
        Classification{Priority::Info,
                       QStringLiteral("주간 보고 자료 송부 (보낸메일)"),
                       QStringLiteral("보고"), true},
        1);
    return;
  }
  db->updateClassification(
      r.id,
      Classification{Priority::Waiting,
                     QStringLiteral("전원 시퀀스 측정 결과 재확인 요청"),
                     QStringLiteral("FPGA-Power"), true},
      1);
}
}  // namespace

qint64 seedDatabase(const QString& dataDir, const QString& emlFolder,
                    const QString& backupDir, qint64 now) {
  apppaths::setDataDirOverride(dataDir);
  AppSettings s;
  s.sourceKind = QStringLiteral("eml");
  s.emlFolder = emlFolder;
  s.backupDir = backupDir;
  s.save(apppaths::settingsPath());
  MailDatabase db;
  QString err;
  db.open(apppaths::dbPath(), &err);
  BackupService svc(db, s, apppaths::dataDir());
  const BackupReport rep = svc.runBackupNow(now);
  std::cout << rep.summary().toStdString() << "\n";
  qint64 idImportant = 0;
  MailQuery all;
  all.limit = 50;
  for (const MailRow& r : db.listMails(all)) {
    classifyRow(&db, r, &idImportant);
  }
  db.close();
  return idImportant;
}

}  // namespace smokeutil
