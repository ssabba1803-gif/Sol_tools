#pragma once

#include <QDialog>
#include <QString>

#include <atomic>
#include <functional>
#include <memory>

#include "core/PstBackupService.h"
#include "core/PstPort.h"
#include "core/PstTypes.h"

class QCheckBox;
class QCloseEvent;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QThread;

// "PST로 백업…" dialog: choose .pst path + folder scope, then run the
// Classic Outlook COM backup in a worker thread with progress and cancel.
class PstBackupDialog : public QDialog {
  Q_OBJECT
 public:
  using PortFactory = std::function<std::unique_ptr<pstbackup::PstPort>()>;

  explicit PstBackupDialog(const QString& defaultPath,
                           PortFactory factory = {},
                           QWidget* parent = nullptr);
  ~PstBackupDialog() override;

  QString pstPath() const;
  void setPstPath(const QString& path);
  bool running() const { return m_running; }
  pstbackup::Report lastReport() const { return m_last; }
  QPushButton* startButton() const { return m_start; }
  QPushButton* cancelButton() const { return m_cancel; }
  QLabel* statusLabel() const { return m_status; }
  QLabel* errorLabel() const { return m_error; }
  QProgressBar* progressBar() const { return m_bar; }
  void startBackup();

 signals:
  void backupFinished();

 protected:
  void closeEvent(QCloseEvent* e) override;

 private slots:
  void onBrowse();
  void onCancelClicked();

 private:
  void buildUi();
  void cleanupThread();
  void onProgress(const pstbackup::Progress& p);
  void onDone(const pstbackup::Report& rep);

  PortFactory m_factory;
  QLineEdit* m_path = nullptr;
  QCheckBox* m_inbox = nullptr;
  QCheckBox* m_sent = nullptr;
  QCheckBox* m_keep = nullptr;
  QProgressBar* m_bar = nullptr;
  QLabel* m_status = nullptr;
  QLabel* m_error = nullptr;
  QPushButton* m_start = nullptr;
  QPushButton* m_cancel = nullptr;
  QPushButton* m_close = nullptr;
  QThread* m_thread = nullptr;
  std::shared_ptr<std::atomic_bool> m_cancelFlag;
  bool m_running = false;
  bool m_closeWhenDone = false;
  pstbackup::Report m_last;
};
