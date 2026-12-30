#include "ui/SettingsDrawer.h"

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTimeEdit>

#include "ui/ToggleSwitch.h"

void SettingsDrawer::load(const AppSettings& s) {
  const QSignalBlocker kindBlock(m_kind);
  const int k = m_kind->findData(s.sourceKind);
  m_kind->setCurrentIndex(k >= 0 ? k : m_kind->findData(QStringLiteral("eml")));
  m_emlFolder->setText(s.emlFolder);
  m_imapHost->setText(s.imapHost);
  m_imapPort->setValue(s.imapPort);
  const int sec = m_imapSec->findData(s.imapSecurity);
  m_imapSec->setCurrentIndex(sec >= 0 ? sec : 0);
  m_imapUser->setText(s.imapUser);
  m_pwChanged->setText(s.imapPwChangedAt);
  m_syncInbox->setChecked(s.syncInbox);
  m_syncSent->setChecked(s.syncSent);
  m_syncFolders->setText(s.syncFolders);
  m_baseUrl->setText(s.baseUrl);
  m_apiKey->setText(s.apiKey);
  m_modelId->setText(s.modelId);
  m_thinking->setChecked(s.thinking);
  m_timeout->setValue(AppSettings::clampTimeout(s.timeoutSec));
  m_backupDir->setText(s.backupDir);
  const int pi = m_period->findData(s.backupPeriod);
  m_period->setCurrentIndex(pi >= 0 ? pi : 0);
  const QTime bt = QTime::fromString(s.backupTime, QStringLiteral("HH:mm"));
  m_backupTime->setTime(bt.isValid() ? bt : QTime(0, 0));
  const QTime st =
      QTime::fromString(s.weeklyScanTime, QStringLiteral("HH:mm"));
  m_scanTime->setTime(st.isValid() ? st : QTime(6, 0));
  m_toast->setChecked(s.importantToast);
  updateKindFields();
}

AppSettings SettingsDrawer::collect() const {
  AppSettings a;
  a.sourceKind = m_kind->currentData().toString();
  a.emlFolder = m_emlFolder->text().trimmed();
  a.imapHost = m_imapHost->text().trimmed();
  a.imapPort = m_imapPort->value();
  a.imapSecurity = m_imapSec->currentData().toString();
  a.imapUser = m_imapUser->text().trimmed();
  a.imapPwChangedAt = m_pwChanged->text().trimmed();
  a.syncInbox = m_syncInbox->isChecked();
  a.syncSent = m_syncSent->isChecked();
  a.syncFolders = m_syncFolders->text().trimmed();
  a.baseUrl = m_baseUrl->text().trimmed();
  a.apiKey = m_apiKey->text();
  a.modelId = m_modelId->text().trimmed();
  a.thinking = m_thinking->isChecked();
  a.timeoutSec = AppSettings::clampTimeout(m_timeout->value());
  a.backupDir = m_backupDir->text().trimmed();
  a.backupPeriod = m_period->currentData().toString();
  a.backupTime = m_backupTime->time().toString(QStringLiteral("HH:mm"));
  a.weeklyScanTime = m_scanTime->time().toString(QStringLiteral("HH:mm"));
  a.autoBackup = true;
  a.importantToast = m_toast->isChecked();
  return a;
}

void SettingsDrawer::setTab(int index) {
  const int i = qBound(0, index, 2);
  m_tabBtn[i]->setChecked(true);
  m_stack->setCurrentIndex(i);
}

int SettingsDrawer::tab() const {
  return m_stack->currentIndex();
}

void SettingsDrawer::setStatus(QLabel* label, bool ok, const QString& msg) {
  if (!label) {
    return;
  }
  label->setText(msg);
  label->setStyleSheet(ok ? QStringLiteral("color:#4ADE80;")
                          : QStringLiteral("color:#F87171;"));
}

void SettingsDrawer::setAccountStatus(bool ok, const QString& msg) {
  setStatus(m_accountStatus, ok, msg);
}

void SettingsDrawer::setLlmStatus(bool ok, const QString& msg) {
  setStatus(m_llmStatus, ok, msg);
}

void SettingsDrawer::setModels(const QStringList& ids) {
  const QSignalBlocker b(m_modelsCombo);
  m_modelsCombo->clear();
  m_modelsCombo->addItems(ids);
  m_modelsCombo->setVisible(!ids.isEmpty());
  m_modelsMsg->setText(
      QStringLiteral("모델 %1개 불러옴 — 선택하면 Model ID에 적용").arg(ids.size()));
  m_modelsMsg->setStyleSheet(QStringLiteral("color:#86A99A;"));
}

void SettingsDrawer::setModelsStatus(const QString& msg, bool ok) {
  m_modelsMsg->setText(msg);
  m_modelsMsg->setStyleSheet(
      ok ? QStringLiteral("color:#86A99A;") : QStringLiteral("color:#F87171;"));
}

void SettingsDrawer::setBackupStatus(bool ok, const QString& msg) {
  setStatus(m_backupStatus, ok, msg);
}

void SettingsDrawer::setPwAgeHint(const QString& msg, bool warn) {
  m_pwAgeHint->setText(msg);
  m_pwAgeHint->setStyleSheet(warn ? QStringLiteral("color:#FBBF24;")
                                  : QStringLiteral("color:#77778A;"));
}

void SettingsDrawer::focusPasswordField() {
  setTab(0);
  const bool isImap = m_kind->currentData().toString() ==
                      QStringLiteral("imap");
  if (!isImap) {
    m_kind->setFocus();
    return;
  }
  m_pwField->setFocus();
}

void SettingsDrawer::setBusy(bool busy) {
  const bool on = !busy;
  QPushButton* buttons[] = {m_testAccountBtn, m_backupBtn, m_scanBtn,
                            m_schedBtn};
  for (QPushButton* b : buttons) {
    if (b) {
      b->setEnabled(on);
    }
  }
  if (m_pstBtn) {
    m_pstBtn->setEnabled(on && m_pstAvailable);
  }
}
