#pragma once

#include <QHash>
#include <QImage>
#include <QMainWindow>
#include <QSet>
#include <QStringList>

#include <functional>
#include <memory>
#include "core/AiClient.h"
#include "core/AiQueue.h"
#include "core/AppSettings.h"
#include "core/MailDatabase.h"
#include "core/MailTypes.h"

class AttachmentStore; class CleanupDialog; class FolderSidebar;
class MailListView; class MailPopupWindow; class MailPreview;
class PstBackupDialog; class PstImportDialog; class SettingsDrawer;
class QFrame; class QLabel; class QLineEdit; class QNetworkAccessManager;
class QPushButton; class QSplitter; class QSystemTrayIcon;
class QKeyEvent; class QMenu; class QThread; class QTimer; class QToolButton;
struct BackupReport; struct FetchResult;

class MainWindow : public QMainWindow {
  Q_OBJECT
 public:
  using ConfirmHook = std::function<bool(const QString&, const QString&)>;
  explicit MainWindow(const QString& dataDirOverride = QString(),
                      QWidget* parent = nullptr);
  ~MainWindow() override;
  MailPreview* preview() const { return m_preview; }
  SettingsDrawer* drawer() const { return m_drawer; }
  MailListView* listView() const { return m_list; }
  FolderSidebar* sidebar() const { return m_sidebar; }
  QSplitter* splitter() const { return m_splitter; }
  QLabel* statusBadge() const { return m_statusBadge; }
  MailPopupWindow* popup() const { return m_popup; }
  AppSettings settings() const { return m_settings; }
  MailDatabase* db() { return &m_db; } bool busy() const { return m_busy; }
  ListMode listMode() const { return m_listMode; }
  bool hasImportantBadge() const { return m_badgeOn; }
  bool sidebarOpen() const { return m_settings.sidebarOpen; }
  QString countBase() const { return m_countBase; }
  QMenu* listMenu() const { return m_listMenu; }
  void setConfirmHook(ConfirmHook cb) { m_confirm = std::move(cb); }
  void showDrawer(bool on); void setListMode(ListMode mode); void clearBadge();
  void setSidebarOpen(bool open); void selectSidebarKey(const QString& key);
  void notifyImportantMail(qint64 mailId, const QString& subject);
  void openMailPopup(qint64 id);

 signals:
  void badgeChanged(bool on);
 protected:
  void changeEvent(QEvent* e) override;
  void closeEvent(QCloseEvent* e) override;
  bool eventFilter(QObject* obj, QEvent* e) override;
  void keyPressEvent(QKeyEvent* e) override;
 private slots:
  void onSearchChanged(); void onAiSearchTimer();
  void onAiSearchParsed(const AiSearchIntent& intent, bool ok,
                        const QString& error, const QString& question);
  void onFromChip(bool on); void onToChip(bool on); void onAttachChip(bool on);
  void onMailSelected(qint64 id); void onMailActivated(qint64 id);
  void onSidebarActivated(const QString& key);
  void onShowImages(const QStringList& urls);
  void onListContextMenu(const QPoint& pos);
  void onDeleteRequested(const QVector<qint64>& ids, bool permanent);
  void onReadStateRequested(const QVector<qint64>& ids, bool read);
  void onDrawerSave(const AppSettings& s); void onDrawerClose();
  void onTestAccount();
  void onTestLlm(const QString& baseUrl, const QString& apiKey);
  void onFetchModels(const QString& baseUrl, const QString& apiKey);
  void onChatTest(const QString& question);
  void onChatReply(bool ok, int ms, const QString& msg);
  void onLlmModels(const QStringList& ids); void onLlmModelsError(
      const QString& msg);
  void onLlmTestFinished(bool ok, int ms, const QString& msg);
  void onBackupNow(); void onPstBackup(); void onPstImport();
  void onInstallSchedule(); void onCleanupScan(); void onCleanupBanner();
  void onCleanupApply(qint64 id); void onCleanupDismiss(qint64 id);
  void onMailClassified(qint64 id, const Classification& c, bool ok);
  void onAiDrained(); void onSidebarToggled(bool open);
  void onWinMaximize(); void onWinMinimize(); void onWinClose();

 private:
  void buildUi(); void buildTopBar(QWidget* root); void wireSignals();
  void reloadList(); void refreshNow();
  MailQuery buildQuery() const;
  QVector<qint64> cleanupCandidateMailIds() const;
  void refreshSidebar(); void refreshBanner(); void updateListModeButtons();
  void applySidebarOpen(); void applySplitterState(); void saveSplitterState();
  void initialImport();
  void syncFromOutlookAsync(const AppSettings& s);
  void onOutlookFetchDone(const FetchResult& fr);
  void onSyncProgress(const QString& msg);
  void applyMaximizedState(bool maximized); void setStatus(const QString& text);
  void onBackupDone(const BackupReport& rep);
  void enqueueUnclassified(); void loadSettingsIntoDrawer();
  void markMailRead(qint64 id); void setBadge(bool on);
  void copySelectionField(const QVector<qint64>& ids, bool subject);
  void moveToDeleted(const QVector<qint64>& ids);
  void deleteMailPermanently(const QVector<qint64>& ids);
  bool confirmAction(const QString& title, const QString& text);
  void showTrayToast(const QString& subject);
  void fetchRemoteImage(const QString& url);
  void onRemoteImageDone(const QString& url);
  AppSettings mergedSettings(const AppSettings& s) const;
  bool beginBusy(); void endBusy();
  MailDatabase m_db;
  AppSettings m_settings;
  std::unique_ptr<AttachmentStore> m_store;
  AiClient m_ai;
  std::unique_ptr<AiQueue> m_aiQueue;
  QNetworkAccessManager* m_nam = nullptr; QTimer* m_aiSearchTimer = nullptr;
  ListMode m_listMode = ListMode::ByPriority;
  QString m_sidebarKey = QStringLiteral("all"), m_scope;
  bool m_attachOnly = false, m_badgeOn = false; bool m_busy = false;
  QSet<qint64> m_badgeIds;
  QHash<QString, QImage> m_remoteImages;
  int m_pendingImageCount = 0; qint64 m_currentMailId = 0;
  QString m_aiFrom; qint64 m_aiAfterMs = 0, m_aiBeforeMs = 0;
  QString m_countBase;
  QMenu* m_listMenu = nullptr;
  ConfirmHook m_confirm;
  CleanupDialog* m_cleanupDialog = nullptr; QSystemTrayIcon* m_tray = nullptr;
  PstBackupDialog* m_pstDialog = nullptr;
  PstImportDialog* m_pstImportDialog = nullptr;
  MailPopupWindow* m_popup = nullptr;
  QThread *m_outlookThread = nullptr, *m_backupThread = nullptr;
  bool m_outlookSyncing = false;
  QWidget* m_topBar = nullptr;
  QLabel *m_iconLabel = nullptr, *m_countLabel = nullptr;
  QLabel* m_statusBadge = nullptr;
  QToolButton *m_sidebarToggle = nullptr, *m_settingsBtn = nullptr;
  QToolButton *m_minBtn = nullptr, *m_maxBtn = nullptr, *m_closeBtn = nullptr;
  QLineEdit* m_search = nullptr;
  QPushButton *m_fromChip = nullptr, *m_toChip = nullptr;
  QPushButton *m_attachChip = nullptr;
  QWidget *m_body = nullptr;
  QSplitter* m_splitter = nullptr;
  QWidget* m_listPane = nullptr;
  FolderSidebar* m_sidebar = nullptr;
  QPushButton *m_modeDateBtn = nullptr, *m_modeSenderBtn = nullptr;
  QPushButton *m_modeAiBtn = nullptr;
  QPushButton* m_cleanupBanner = nullptr;
  MailListView *m_list = nullptr; MailPreview *m_preview = nullptr;
  SettingsDrawer *m_drawer = nullptr;
};
