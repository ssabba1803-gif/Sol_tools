#pragma once

#include <QWidget>

#include "core/AppSettings.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;

// Simple Naver IMAP section shown in the account tab when the Naver kind is
// selected: account, app password, fixed server/port, recent count, actions.
class NaverImapPanel : public QWidget {
  Q_OBJECT
 public:
  explicit NaverImapPanel(QWidget* parent = nullptr);
  void load(const AppSettings& s);
  void collect(AppSettings* a) const;
  void clearPassword();
  void setBusy(bool busy);
  QLineEdit* accountEdit() const { return m_account; }
  QLineEdit* passwordEdit() const { return m_password; }
  QSpinBox* recentSpin() const { return m_recent; }
  QLabel* serverLabel() const { return m_server; }
  QLabel* hintLabel() const { return m_hint; }
  QPushButton* testButton() const { return m_testBtn; }
  QPushButton* syncButton() const { return m_syncBtn; }
  QPushButton* disconnectButton() const { return m_disconnectBtn; }
  QPushButton* backupButton() const { return m_backupBtn; }
  QPushButton* restoreButton() const { return m_restoreBtn; }
 signals:
  void testRequested();
  void syncRequested();
  void disconnectRequested();
  void backupRequested();
  void restoreRequested();

 private:
  QLineEdit* m_account = nullptr;
  QLineEdit* m_password = nullptr;
  QLabel* m_server = nullptr;
  QSpinBox* m_recent = nullptr;
  QLabel* m_hint = nullptr;
  QPushButton* m_testBtn = nullptr;
  QPushButton* m_syncBtn = nullptr;
  QPushButton* m_disconnectBtn = nullptr;
  QPushButton* m_backupBtn = nullptr;
  QPushButton* m_restoreBtn = nullptr;
  QString m_host = QStringLiteral("imap.naver.com");
  int m_port = 993;
};
