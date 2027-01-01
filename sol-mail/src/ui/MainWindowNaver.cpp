#include <QDir>
#include <QMetaObject>
#include <QThread>

#include "core/AppPaths.h"
#include "core/AppSettings.h"
#include "core/ImapConfig.h"
#include "core/ImapRestore.h"
#include "core/ImapRestoreUtil.h"
#include "core/MailSourceFactory.h"
#include "core/SecretStore.h"
#include "ui/MainWindow.h"
#include "ui/NaverImapPanel.h"
#include "ui/SettingsDrawer.h"

namespace {

bool removeStoredPassword(const AppSettings& s, QString* err) {
  SecretStore* store = sharedSecretStore();
  if (!store) {
    return false;
  }
  if (s.naverImapAccount.trimmed().isEmpty()) {
    return true;
  }
  return store->remove(imapPasswordKey(s.naverImapHost, s.naverImapAccount),
                       err);
}

QString restoreMailDir(const AppSettings& s) {
  const QString bd = s.backupDir.trimmed().isEmpty()
                         ? apppaths::defaultBackupDir()
                         : s.backupDir.trimmed();
  return QDir(bd).filePath(QStringLiteral("mail"));
}

}  // namespace

void MainWindow::onNaverSync() {
  if (m_busy || m_outlookSyncing) {
    return;
  }
  const AppSettings s = mergedSettings(m_drawer->collect());
  if (!isNaverImapKind(s.sourceKind)) {
    return;
  }
  QString err;
  const ImapConfig cfg = imapConfigFromSettings(s);
  if (!imapConfigValid(cfg, &err)) {
    m_drawer->setAccountStatus(false, err);
    setStatus(QStringLiteral("네이버 IMAP 동기화 실패 — ") + err);
    return;
  }
  m_settings = s;
  m_settings.save(apppaths::settingsPath());
  syncFromServerAsync(m_settings);
}

void MainWindow::onNaverDisconnect() {
  const AppSettings s0 = mergedSettings(m_drawer->collect());
  QString err;
  const bool removed = removeStoredPassword(s0, &err);
  AppSettings s = s0;
  s.naverImapPassword.clear();
  m_settings = s;
  m_settings.save(apppaths::settingsPath());
  m_drawer->naverPanel()->clearPassword();
  const QString msg =
      removed ? QStringLiteral(
                    "연결 해제 완료 — 저장된 앱 비밀번호를 삭제했습니다.")
              : QStringLiteral("연결 해제 실패 — ") + err;
  m_drawer->setAccountStatus(removed, msg);
  setStatus(msg);
}

void MainWindow::onNaverRestore() {
  if (m_busy || m_outlookSyncing) {
    return;
  }
  const AppSettings s = mergedSettings(m_drawer->collect());
  if (!isNaverImapKind(s.sourceKind)) {
    return;
  }
  const ImapConfig cfg = imapConfigFromSettings(s);
  QString err;
  if (!imapConfigValid(cfg, &err)) {
    m_drawer->setAccountStatus(false, err);
    setStatus(QStringLiteral("복원 실패 — ") + err);
    return;
  }
  const QStringList files = imapCollectEmlFiles(restoreMailDir(s));
  if (files.isEmpty()) {
    const QString msg =
        QStringLiteral("백업 폴더에 .eml 메일이 없습니다. 먼저 백업"
                       "(EML 내보내기)을 실행하세요.");
    m_drawer->setAccountStatus(false, msg);
    setStatus(msg);
    return;
  }
  const QString text =
      QStringLiteral("로컬 백업 .eml %1통을 네이버 받은메일함(INBOX)으로 "
                     "업로드할까요?\n· 대상 계정: %2\n· 대상 폴더: INBOX\n"
                     "· 서버 기존 메일은 삭제·수정하지 않습니다.\n"
                     "· 이미 복원한 메일은 건너뜁니다.")
          .arg(files.size())
          .arg(cfg.account);
  if (!confirmAction(QStringLiteral("네이버 받은메일함으로 복원"), text)) {
    return;
  }
  if (!beginBusy()) {
    return;
  }
  m_settings = s;
  m_settings.save(apppaths::settingsPath());
  const QString journal =
      QDir(apppaths::dataDir())
          .filePath(QStringLiteral("naver_restore_journal.json"));
  m_drawer->setAccountStatus(true, QStringLiteral("네이버 복원 중…"));
  setStatus(QStringLiteral("네이버 복원 중…"));
  QThread* th = QThread::create([this, cfg, files, journal]() {
    ImapRestoreService svc(cfg, journal);
    const ImapRestoreReport rep = svc.restoreFiles(files);
    QMetaObject::invokeMethod(
        this, [this, rep]() {
          QString msg = QStringLiteral("네이버 복원 — ") + rep.summary();
          if (!rep.error.isEmpty()) {
            msg += QStringLiteral(" · ") + rep.error;
          } else if (!rep.failures.isEmpty()) {
            msg += QStringLiteral(" · ") + rep.failures.first();
          }
          const bool ok = rep.ok();
          m_drawer->setAccountStatus(ok, msg);
          setStatus(msg);
          endBusy();
        },
        Qt::QueuedConnection);
  });
  m_backupThread = th;
  connect(th, &QThread::finished, this, [this, th]() {
    if (m_backupThread == th) {
      m_backupThread = nullptr;
    }
    th->deleteLater();
  });
  th->start();
}
