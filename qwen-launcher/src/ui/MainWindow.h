#pragma once

#include <QElapsedTimer>
#include <QHash>
#include <QMainWindow>
#include <QStringList>
#include <QVector>

#include "agent/AgentTypes.h"
#include "core/ChatTypes.h"
#include "core/CommandPlanner.h"
#include "core/FolderLogScanner.h"
#include "core/Settings.h"

class ChatClient;
class ChatSession;
class ChatStore;
class ChatView;
class InputBar;
class QFileInfo; class QImage;
class RunProcess;
class SettingsDrawer;
class TitleBar;
class QSystemTrayIcon;
class QTimer;

struct PendingContext {
  QString label;
  QString text;
};

class MainWindow : public QMainWindow {
  Q_OBJECT
 public:
  explicit MainWindow(const QString& dataDirOverride = QString(),
                      QWidget* parent = nullptr);
  ~MainWindow() override;

  ChatView* chatView() const { return m_chat; }
  SettingsDrawer* drawer() const { return m_drawer; }
  InputBar* inputBar() const { return m_input; }
  TitleBar* titleBar() const { return m_title; }
  ChatSession* session() const { return m_session; }
  ChatClient* client() const { return m_client; }
  ChatStore* store() const { return m_store; }
  AppSettings settings() const { return m_settings; }

  void applySettings(const AppSettings& s);
  void showDrawer(bool on);
  void setDoneBadge(bool on);
  bool hasDoneBadge() const { return m_badgeOn; }
  void attachPath(const QString& path);
  void attachPlainFile(const QFileInfo& fi);
  void attachExcerptFile(const QFileInfo& fi);
  void addImagePending(const QImage& img, const QString& name);
  void wireImagePaste();
  void attachLogFile(const QString& path);
  void handleSendText(const QString& text);
  void refreshConversations();

 signals:
  void badgeChanged(bool on);

 protected:
  void dragEnterEvent(QDragEnterEvent* e) override;
  void dropEvent(QDropEvent* e) override;
  void changeEvent(QEvent* e) override;
  void closeEvent(QCloseEvent* e) override;
  void keyPressEvent(QKeyEvent* e) override;
  void resizeEvent(QResizeEvent* e) override;

 private slots:
  void onSend(const QString& text);
  void onStop();
  void onRetryRequested(int viewId);
  void onAttach();
  void onFilesDropped(const QStringList& paths);
  void onAttachmentRemoved(int index);
  void onSaveSettings(const AppSettings& s);
  void onTestRequested(const QString& baseUrl, const QString& key,
                       const QString& modelId);
  void onFetchModelsRequested(const QString& baseUrl, const QString& key);
  void onModelsFetched(const QStringList& ids);
  void onModelsError(const QString& msg);
  void onTestFinished(bool ok, int ms, const QString& msg);
  void onRunRequested(const CommandPlan& plan);
  void onRunOutput(const QString& chunk);
  void onRunFinished(int code, bool aborted);
  void onUserAdded(int id, const QString& text, const QStringList& chips,
                   bool queued);
  void onUserDequeued(int id);
  void onAssistantStarted(int id);
  void onAssistantDelta(int id, const QString& delta);
  void onAssistantFinished(int id, bool aborted, bool error);
  void onAssistantError(int id, const QString& message);
  void onSessionBusy(bool busy);
  void onConversationLoaded();
  void onNewChat();
  void onSettingsToggled(bool on);
  void onConversationOpen(const QString& id);
  void onConversationDelete(const QString& id);
  void onDeleteAllConversations();
 private:
  void buildUi();
  void wireSignals();
  void wireToolSignals();
  void updateBusy(); void updateConnState();
  void applyMaximizedState(bool maximized);
  void notifyDone(bool ok);
  void ensureTray();
  void updateActivity();
  void scanAndAttachFolder(const QString& path);
  void addPending(const QString& label, const QString& text);
  void syncAttachmentLabels();
  void runMakeRequest(const QString& text, const QStringList& detected,
                      const QStringList& chips);
  void finishSend(const QString& t, const QVector<PendingContext>& blocks,
                  const QStringList& chips, const QStringList& detected);
  void appendScanResults(const QVector<FolderScanResult>& results,
                         const QStringList& detected,
                         QVector<PendingContext>& blocks,
                         QStringList& chips);
  void appendAttachedFolder(const FolderScanResult& r);

  QString m_dataDir;
  QString m_settingsFile;
  AppSettings m_settings;
  ChatStore* m_store = nullptr;
  ChatClient* m_client = nullptr;
  ChatSession* m_session = nullptr;
  TitleBar* m_title = nullptr;
  ChatView* m_chat = nullptr;
  InputBar* m_input = nullptr;
  SettingsDrawer* m_drawer = nullptr;
  QSystemTrayIcon* m_tray = nullptr;
  RunProcess* m_run = nullptr;
  QVector<PendingContext> m_pending;
  QHash<int, int> m_viewIds;
  QHash<int, int> m_toolViews;
  QTimer* m_newChatTimer = nullptr;
  bool m_newChatArmed = false;
  QString m_runOutput;
  int m_runCardId = -1;
  bool m_badgeOn = false;
  bool m_connFailed = false;
  bool m_gotFirstToken = false;
  int m_lastUserViewId = -1;
  QTimer* m_activityTimer = nullptr;
  QElapsedTimer m_streamTimer;
};
