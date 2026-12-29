#include "MainWindow.h"

#include <QDir>
#include <QFileInfo>
#include <QTextCursor>

#include "FileTree.h"
#include "GlobalSearchPanel.h"
#include "ShortcutsPanel.h"
#include "core/Settings.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"

void MainWindow::openGlobalSearch(bool withReplace)
{
    QString seed;
    CodeView* view = currentView();
    const QTextCursor cur =
        view ? view->editor()->textCursor() : QTextCursor();
    const QString sel = cur.hasSelection() ? cur.selectedText() : QString();
    const bool single = !sel.contains(QChar::ParagraphSeparator);
    if (!sel.isEmpty() && single && sel.size() < 120) {
        seed = sel;
    }
    QString root;
    if (m_tree && !m_tree->rootFolder().isEmpty()) {
        root = m_tree->rootFolder();
    } else if (view && !view->editor()->filePath().isEmpty()) {
        root = QFileInfo(view->editor()->filePath()).absolutePath();
    }
    if (root.isEmpty()) {
        root = Settings::lastFolder();
    }
    if (root.isEmpty()) {
        root = QDir::homePath();
    }
    if (m_shortcutsPanel && m_shortcutsPanel->isVisible()) {
        m_shortcutsPanel->closePanel();
    }
    m_searchPanel->open(root, withReplace, seed);
}

void MainWindow::onJumpRequested(const QString& path, int line, int col,
                                 int len)
{
    m_pendingJumpPath = path;
    m_pendingJumpLine = line;
    m_pendingJumpCol = col;
    m_pendingJumpLen = len;
    const int idx = findTabByPath(path);
    if (idx >= 0) {
        activateTab(idx);
        applyPendingJump(path);
        return;
    }
    openFileAsync(path);
}

void MainWindow::applyPendingJump(const QString& path)
{
    if (m_pendingJumpPath != path) {
        return;
    }
    CodeView* view = currentView();
    if (!view || view->editor()->filePath() != path) {
        return;
    }
    const int line = m_pendingJumpLine;
    const int col = m_pendingJumpCol;
    const int len = m_pendingJumpLen;
    m_pendingJumpPath.clear();
    view->editor()->selectRange(qMax(0, line - 1), col, len);
    view->editor()->setFocus();
}

void MainWindow::onReplaceRequested(const QStringList& paths)
{
    applyGlobalReplace(paths);
}
