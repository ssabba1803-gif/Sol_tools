#include <QFileInfo>
#include <QScrollBar>
#include <QSettings>
#include <QTabBar>
#include <QTimer>
#include "FileTree.h"
#include "MainWindow.h"
#include "SessionRestore.h"
#include "TabBar.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"
namespace {
QSettings sessionSettings()
{
    return QSettings(QSettings::IniFormat, QSettings::UserScope,
                     QStringLiteral("ssabba1803"),
                     QStringLiteral("Sol Editor"));
}
bool sessionAllowed()
{
    return !qEnvironmentVariableIsSet("RTL_EDITOR_NO_SESSION");
}
}  // namespace
SessionState MainWindow::collectSession() const
{
    SessionState s;
    s.folder = m_tree ? m_tree->rootFolder() : QString();
    const int cur = m_tabBar ? m_tabBar->currentIndex() : 0;
    const int n = tabCount();
    for (int i = 0; i < n; ++i) {
        CodeView* v = viewAt(i);
        if (!v) {
            continue;
        }
        EditorWidget* ed = v->editor();
        const QString path = ed->filePath();
        if (path.isEmpty()) {
            continue;
        }
        SessionTab t;
        t.path = path;
        t.cursorLine = ed->cursorLine();
        t.cursorCol = ed->cursorColumn();
        t.scroll = ed->verticalScrollBar()->value();
        t.bookmarks = ed->bookmarks();
        s.tabs.append(t);
        if (i == cur) {
            s.activeTab = s.tabs.size() - 1;
        }
    }
    return s;
}
void MainWindow::saveSession()
{
    if (!sessionAllowed()) {
        return;
    }
    QSettings s = sessionSettings();
    SessionStore::save(s, collectSession());
}
void MainWindow::saveSessionTo(QSettings& settings)
{
    SessionStore::save(settings, collectSession());
}
void MainWindow::restoreSessionFrom(const QSettings& settings)
{
    applySessionState(SessionStore::load(settings));
}
void MainWindow::applySessionState(const SessionState& st)
{
    if (!m_restore) {
        m_restore = new SessionRestore();
    }
    m_restore->tabs.clear();
    m_restore->order.clear();
    m_restore->applied.clear();
    m_restore->activePath.clear();
    m_restore->activeActivated = false;
    const bool folderOk = !st.folder.isEmpty()
        && QFileInfo(st.folder).isDir();
    if (folderOk) {
        openFolder(st.folder);
    }
    if (st.tabs.isEmpty()) {
        return;
    }
    const bool hasActive = st.activeTab >= 0 && st.activeTab < st.tabs.size();
    m_restore->activePath = hasActive ? st.tabs.at(st.activeTab).path
                                      : QString();
    for (const SessionTab& t : st.tabs) {
        const bool exists = !t.path.isEmpty() && QFileInfo(t.path).isFile();
        if (!exists) {
            continue;
        }
        m_restore->tabs.insert(t.path, t);
        m_restore->order.append(t.path);
        openFileAsync(t.path);
    }
}
void MainWindow::applyRestoredScroll(CodeView* view, int scroll)
{
    if (!view || !view->editor()) return;
    QScrollBar* vb = view->editor()->verticalScrollBar();
    vb->setValue(qBound(0, scroll, vb->maximum()));
    // Background tabs have maximum()==0 until shown: retry briefly.
    const int tries = view->property("scrollRetry").toInt();
    if (vb->maximum() < scroll && tries < 120) {
        view->setProperty("scrollRetry", tries + 1);
        QTimer::singleShot(25, view, [this, view, scroll]() {
            applyRestoredScroll(view, scroll);
        });
    }
}
void MainWindow::scheduleActivateTab(int idx)
{
    if (idx < 0) {
        return;
    }
    QTimer::singleShot(0, this, [this, idx] { activateTab(idx); });
}
void MainWindow::applyRestoreToView(CodeView* view)
{
    if (!m_restore || !view) {
        return;
    }
    EditorWidget* ed = view->editor();
    const QString path = ed->filePath();
    const auto it = m_restore->tabs.constFind(path);
    const bool pending = it != m_restore->tabs.constEnd()
        && !m_restore->applied.contains(path);
    if (pending) {
        const SessionTab t = it.value();
        m_restore->applied.insert(path);
        ed->setBookmarks(t.bookmarks);
        ed->selectRange(qMax(0, t.cursorLine), qMax(0, t.cursorCol), 0);
        const int scroll = t.scroll;
        // view is the timer's context object: if the tab closes before this
        // fires, Qt cancels the call instead of touching a freed view.
        QTimer::singleShot(0, view, [this, view, scroll] {
            applyRestoredScroll(view, scroll);
        });
    }
    const bool isActive = !m_restore->activePath.isEmpty()
        && path == m_restore->activePath && !m_restore->activeActivated;
    if (isActive) {
        m_restore->activeActivated = true;
        scheduleActivateTab(findTabByPath(path));
    }
}