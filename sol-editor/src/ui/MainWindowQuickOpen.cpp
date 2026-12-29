#include <QDir>
#include <QFileInfo>

#include "FileTree.h"
#include "GlobalSearchPanel.h"
#include "MainWindow.h"
#include "QuickOpenPanel.h"
#include "ShortcutsPanel.h"
#include "core/Settings.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"

void MainWindow::openQuickOpen()
{
    if (!m_quickOpen) {
        return;
    }
    if (m_quickOpen->isVisible()) {
        m_quickOpen->closePanel();
        return;
    }
    QString root;
    if (m_tree && !m_tree->rootFolder().isEmpty()) {
        root = m_tree->rootFolder();
    }
    CodeView* view = currentView();
    const bool fromView = root.isEmpty() && view
        && !view->editor()->filePath().isEmpty();
    if (fromView) {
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
    if (m_searchPanel && m_searchPanel->isVisible()) {
        m_searchPanel->closePanel();
    }
    m_quickOpen->open(root);
}
