#include "ui/MainWindow.h"

#include <QApplication>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QNetworkAccessManager>
#include <QThread>
#include <QTimer>
#include <QVBoxLayout>
#include <QWindow>

#include "core/AppPaths.h"
#include "core/AttachmentStore.h"
#include "core/AppSettings.h"
#include "core/BackupService.h"
#include "ui/AiChatDrawer.h"
#include "ui/AttachmentPanel.h"
#include "ui/CleanupDialog.h"
#include "ui/FolderSidebar.h"
#include "ui/IconLoader.h"
#include "ui/MailListView.h"
#include "ui/MailPreview.h"
#include "ui/MailTextBrowser.h"
#include "ui/SettingsDrawer.h"
#include "ui/Theme.h"
#include "ui/WindowFrameNative.h"

MainWindow::MainWindow(const QString& dataDirOverride, QWidget* parent)
    : QMainWindow(parent) {
  if (!dataDirOverride.trimmed().isEmpty()) {
    apppaths::setDataDirOverride(dataDirOverride);
  }
  setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
  setWindowTitle(QStringLiteral("Sol Mail"));
  setWindowIcon(iconloader::appIcon());
  resize(1460, 900);
  setMinimumSize(1120, 680);
  m_settings = AppSettings::load(apppaths::settingsPath());
  BackupService::cleanupStaleSnapshotTemps(
      m_settings.backupDir.trimmed().isEmpty() ? apppaths::defaultBackupDir()
                                               : m_settings.backupDir);
  m_store = std::make_unique<AttachmentStore>(apppaths::attachmentsDir());
  m_ai.setConfig(m_settings);
  m_nam = new QNetworkAccessManager(this);
  m_aiSearchTimer = new QTimer(this);
  m_aiSearchTimer->setSingleShot(true);
  m_aiSearchTimer->setInterval(650);
  connect(m_aiSearchTimer, &QTimer::timeout, this,
          &MainWindow::onAiSearchTimer);
  m_listMode = listModeFromKey(m_settings.listMode);
  m_aiQueue = std::make_unique<AiQueue>(&m_db, &m_ai);
  buildUi();
  // Windows: native caption drag on the top bar, work-area maximize and
  // DPI-scaled 8-direction resize; controls stay HTCLIENT.
  auto* frame = new WindowFrameNative(this, {
      QStringLiteral("topBar") });
  connect(frame, &WindowFrameNative::maximizedChanged, this,
          &MainWindow::applyMaximizedState);
  wireSignals();
  m_aiChat->setAiAvailable(!m_settings.baseUrl.trimmed().isEmpty());
  m_aiChat->setModelInfo(m_settings.modelId, m_settings.baseUrl);
  loadSettingsIntoDrawer();
  applySidebarOpen();
  applySplitterState();
  updateListModeButtons();
  QString err;
  const bool opened = m_db.open(apppaths::dbPath(), &err);
  if (!opened) {
    m_search->setPlaceholderText(QStringLiteral("DB 열기 실패: ") + err);
    m_preview->clearMail();
    return;
  }
  initialImport();
  refreshSidebar();
  reloadList();
  refreshBanner();
  enqueueUnclassified();
}

MainWindow::~MainWindow() {
  if (m_aiQueue) {
    m_aiQueue->stop();
  }
  m_ai.cancelAll();
  if (m_backupThread) {
    m_backupThread->wait();
    delete m_backupThread;
    m_backupThread = nullptr;
  }
  if (m_outlookThread) {
    m_outlookThread->wait();
    delete m_outlookThread;
    m_outlookThread = nullptr;
  }
  m_db.close();
}

void MainWindow::changeEvent(QEvent* e) {
  QMainWindow::changeEvent(e);
  if (e->type() == QEvent::WindowStateChange) {
    applyMaximizedState(isMaximized());
  }
  if (e->type() == QEvent::ActivationChange && isActiveWindow()) {
    clearBadge();
  }
}

bool MainWindow::eventFilter(QObject* obj, QEvent* e) {
  const bool dragArea = obj == m_topBar || obj == m_iconLabel;
  if (dragArea && e->type() == QEvent::MouseButtonDblClick) {
    onWinMaximize();
    return true;
  }
  if (!dragArea || e->type() != QEvent::MouseButtonPress) {
    return QMainWindow::eventFilter(obj, e);
  }
  auto* me = static_cast<QMouseEvent*>(e);
  if (me->button() != Qt::LeftButton || !windowHandle()) {
    return QMainWindow::eventFilter(obj, e);
  }
  windowHandle()->startSystemMove();
  return true;
}

void MainWindow::selectSidebarKey(const QString& key) {
  m_sidebarKey = key;
  m_sidebar->selectKey(key);
  reloadList();
}
