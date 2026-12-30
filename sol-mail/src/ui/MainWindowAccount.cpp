#include <QDate>
#include <QDateTime>

#include <memory>

#include "core/AppPaths.h"
#include "core/CredentialStore.h"
#include "core/EmlFolderSource.h"
#include "core/ImapSource.h"
#include "core/MailSource.h"
#include "core/MailSourceFactory.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

namespace {

void probeImap(const AppSettings& s, CredentialStore* creds, bool* locked,
               bool* hasPw) {
  *locked = false;
  *hasPw = false;
  if (s.sourceKind != QStringLiteral("imap")) {
    return;
  }
  *locked = imapLockedPersisted(s.imapHost, s.imapUser);
  std::unique_ptr<IMailSource> src = createMailSource(s, creds);
  auto* is = dynamic_cast<ImapSource*>(src.get());
  if (!is) {
    return;
  }
  *locked = *locked || is->isLocked();
  *hasPw = is->hasPassword();
}

QString accountOkMessage(IMailSource* src) {
  QString msg = QStringLiteral("연결 OK — ") + src->displayName();
  auto* eml = dynamic_cast<EmlFolderSource*>(src);
  if (eml) {
    msg += QStringLiteral(" · 메일 %1개").arg(eml->scanCount());
  }
  return msg;
}

}  // namespace

void MainWindow::updatePwBanner() {
  const bool imap = m_settings.sourceKind == QStringLiteral("imap");
  bool locked = false;
  bool hasPw = false;
  probeImap(m_settings, m_creds.get(), &locked, &hasPw);
  const bool due = passwordRefreshDue(
      m_settings.imapPwChangedAt, QDateTime::currentMSecsSinceEpoch());
  const bool need = imap && (locked || !hasPw || due);
  m_pwBanner->setVisible(need);
  if (!imap) {
    m_drawer->setPwAgeHint(QString(), false);
    return;
  }
  const QDate d = QDate::fromString(m_settings.imapPwChangedAt,
                                    QStringLiteral("yyyy-MM-dd"));
  if (!d.isValid()) {
    m_drawer->setPwAgeHint(
        QStringLiteral("마지막 변경일을 입력하면 28일마다 갱신을 안내합니다."),
        false);
    return;
  }
  const qint64 days = d.daysTo(QDate::currentDate());
  const QString suffix = due ? QStringLiteral(" — 변경 권장") : QString();
  m_drawer->setPwAgeHint(
      QStringLiteral("마지막 변경: %1 (%2일 경과)%3")
          .arg(m_settings.imapPwChangedAt)
          .arg(days)
          .arg(suffix),
      due);
}

void MainWindow::onTestAccount() {
  if (!beginBusy()) {
    return;
  }
  const AppSettings s = mergedSettings(m_drawer->collect());
  std::unique_ptr<IMailSource> src = createMailSource(s, m_creds.get());
  QString err;
  const bool ok = src->testConnection(&err);
  const bool focusPw = !ok && s.sourceKind == QStringLiteral("imap") &&
                       err.contains(QStringLiteral("인증"));
  if (ok) {
    m_drawer->setAccountStatus(true, accountOkMessage(src.get()));
  } else {
    m_drawer->setAccountStatus(false, err);
    updatePwBanner();
  }
  if (focusPw) {
    m_drawer->focusPasswordField();
  }
  endBusy();
  if (ok && isOutlookComKind(s.sourceKind)) {
    syncFromOutlookAsync(s);
  }
}

void MainWindow::onPasswordChange(const QString& password) {
  const AppSettings s = mergedSettings(m_drawer->collect());
  m_settings.sourceKind = QStringLiteral("imap");
  m_settings.imapHost = s.imapHost;
  m_settings.imapPort = s.imapPort;
  m_settings.imapSecurity = s.imapSecurity;
  m_settings.imapUser = s.imapUser;
  m_settings.imapPwChangedAt =
      QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd"));
  m_settings.save(apppaths::settingsPath());
  std::unique_ptr<IMailSource> src =
      createMailSource(m_settings, m_creds.get());
  auto* imap = dynamic_cast<ImapSource*>(src.get());
  if (!imap) {
    m_drawer->setAccountStatus(
        false, QStringLiteral("IMAP 서버와 계정을 먼저 입력하세요."));
    return;
  }
  QString err;
  if (!imap->setPassword(password, &err)) {
    m_drawer->setAccountStatus(false, err);
    return;
  }
  m_drawer->load(m_settings);
  m_drawer->setAccountStatus(
      true,
      QStringLiteral("비밀번호를 암호화 저장했습니다. 계정 연결 테스트로 확인하세요."));
  updatePwBanner();
}
