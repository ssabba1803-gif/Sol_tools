#pragma once

#include <QDialog>
#include <QString>

#include <atomic>
#include <functional>
#include <memory>

#include "core/PstImportPort.h"
#include "core/PstImportService.h"

class QCloseEvent;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QThread;

// "PST 불러오기…": pick an existing .pst, then read every folder into the
// local SQLite cache in a worker thread (original file untouched).
class PstImportDialog : public QDialog {
  Q_OBJECT
 public:
  using PortFactory = std::function<std::unique_ptr<pstimport::PstReadPort>()>;

  explicit PstImportDialog(const QString& dataDir, PortFactory factory = {},
                           QWidget* parent = nullptr);
  ~PstImportDialog() override;

  QString pstPath() const;
  void setPstPath(const QString& path);
  bool running() const { return m_running; }
  pstimport::Report lastReport() const { return m_last; }
  QPushButton* startButton() const { return m_start; }
  QPushButton* cancelButton() const { return m_cancel; }
  QLabel* statusLabel() const { return m_status; }
  QLabel* errorLabel() const { return m_error; }
  QProgressBar* progressBar() const { return m_bar; }
  void startImport();

 signals:
  void importFinished(int imported);

 protected:
  void closeEvent(QCloseEvent* e) override;

 private slots:
  void onBrowse();
  void onCancelClicked();

 private:
  void buildUi();
  void cleanupThread();
  void onProgress(const pstimport::Progress& p);
  void onDone(const pstimport::Report& rep);

  QString m_dataDir;
  PortFactory m_factory;
  QLineEdit* m_path = nullptr;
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
  pstimport::Report m_last;
};
