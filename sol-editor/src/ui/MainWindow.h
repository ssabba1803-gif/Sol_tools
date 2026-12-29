#pragma once

#include <QMainWindow>
#include <QPoint>
#include <QStringList>
#include <QVector>
#include <memory>

#include "core/FileLoadService.h"
#include "core/NavHistory.h"
#include "core/ProjectIndex.h"
#include "core/SessionStore.h"

class QFrame;
class QLabel;
class QShortcut;
class QSplitter;
class QStackedWidget;
class QTimer;
class TitleBar;
class TabBar;
class FileTree;
class CodeView;
class ShortcutsPanel;
class GlobalSearchPanel;
class DiffView;
class QuickOpenPanel;
class ProjectIndexService;
struct SessionRestore;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    void openFileAsync(const QString& path);
    void openFolder(const QString& path);
    CodeView* currentView() const;
    CodeView* viewAt(int index) const;
    int tabCount() const;
    bool saveView(CodeView* view);
    FileTree* tree() const { return m_tree; }
    TitleBar* titleBar() const { return m_titleBar; }
    TabBar* tabBar() const { return m_tabBar; }
    ShortcutsPanel* shortcutsPanel() const { return m_shortcutsPanel; }
    GlobalSearchPanel* searchPanel() const { return m_searchPanel; }
    DiffView* diffView() const { return m_diffView; }
    QuickOpenPanel* quickOpenPanel() const { return m_quickOpen; }
    void activateTab(int index);
    void toggleSidebar();
    void openShortcutsPanel();
    void openGlobalSearch(bool withReplace);
    // v1.2: split diff, quick open, compare, F12 navigation, session.
    bool openDiff(const QString& left, const QString& right);
    void closeDiff();
    void openQuickOpen();
    void openCompare();
    void navigateBack(); void navigateForward();
    void setCompareBase(const QString& path);
    QString compareBase() const { return m_compareBase; }
    bool hasProjectIndex() const { return m_projectIndex != nullptr; }
    SessionState collectSession() const;
    void saveSessionTo(QSettings& settings);
    void restoreSessionFrom(const QSettings& settings);
    void applySessionState(const SessionState& state);
    void saveSession();

signals:
    void fileLoaded(const QString& path);
    void startupDone();
    void projectIndexReady();

protected:
    void closeEvent(QCloseEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    void changeEvent(QEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void onOpenFolderClicked(); void onOpenFileClicked(); void onSaveClicked();
    void onTabCloseRequested(int index); void onTabCurrentChanged(int index);
    void onLoaded(const LoadedText& result);
    void onTreeFileActivated(const QString& path);
    void onTreeContextMenu(const QPoint& pos);
    void onToastTimeout(); void onToggleMaximize();
    void onJumpRequested(const QString& path, int line, int col, int len);
    void onReplaceRequested(const QStringList& paths);
    void onShortcutsChanged();

private:
    void buildUi(); QWidget* createWelcome();
    void wireView(CodeView* view);
    CodeView* createViewForFile(const QString& path);
    void addView(CodeView* view, const QString& title);
    int findTabByPath(const QString& path) const;
    int indexOfView(CodeView* view) const;
    void updateTabTitle(CodeView* view);
    void updateWindowTitle(); void updatePathLabel();
    void showToast(const QString& message); void positionToast();
    void applyMaximizedState(bool maximized);
    bool maybeSave(CodeView* view);
    void loadNextQueued(); void applyShortcuts(); void cycleTab();
    void applyPendingJump(const QString& path);
    void applyGlobalReplace(const QStringList& paths);
    void startProjectIndex(const QString& root);
    void onProjectIndexed(const QString& root,
                          std::shared_ptr<ProjectIndex> index);
    void onDefinitionRequested(CodeView* view, const QString& token,
                               int line, int col, int len);
    void pushNav(const NavLoc& loc); NavLoc currentNavLoc() const;
    void applyNavLoc(const NavLoc& loc);
    void applyRestoreToView(CodeView* view);
    void broadcastModuleSources();
    void applyRestoredScroll(CodeView* view, int scroll);
    void scheduleActivateTab(int idx); void initV12(); void showMainMenu();
    void positionOverlays(); void updateTitleRow();

    QFrame* m_frame = nullptr;
    QWidget* m_capsule = nullptr, *m_dragStrip = nullptr;
    TitleBar* m_titleBar = nullptr;
    QSplitter* m_splitter = nullptr;
    QWidget* m_sideBar = nullptr;
    QLabel* m_folderLabel = nullptr;
    FileTree* m_tree = nullptr;
    QStackedWidget* m_bodyStack = nullptr;
    QWidget* m_welcome = nullptr;
    QStackedWidget* m_tabPages = nullptr;
    TabBar* m_tabBar = nullptr;
    QLabel* m_toast = nullptr;
    QTimer* m_toastTimer = nullptr;
    QTimer* m_startupTimer = nullptr;
    FileLoadService* m_loader = nullptr;
    ShortcutsPanel* m_shortcutsPanel = nullptr;
    GlobalSearchPanel* m_searchPanel = nullptr;
    DiffView* m_diffView = nullptr;
    QuickOpenPanel* m_quickOpen = nullptr;
    ProjectIndexService* m_symbolService = nullptr;
    std::shared_ptr<const ProjectIndex> m_projectIndex;
    std::shared_ptr<const QHash<QString, QString>> m_moduleSources;
    SessionRestore* m_restore = nullptr;
    NavHistory m_nav; QString m_compareBase;
    QVector<QShortcut*> m_shortcuts;
    QStringList m_loadQueue;
    QString m_pendingJumpPath;
    int m_pendingJumpLine = 0, m_pendingJumpCol = 0, m_pendingJumpLen = 0;
    bool m_startupNotified = false;
};
