#include "MainWindow.h"

#include <QShortcut>
#include <QSplitter>

#include "GlobalSearchPanel.h"
#include "ShortcutsPanel.h"
#include "TitleBar.h"
#include "core/Shortcuts.h"

void MainWindow::toggleSidebar()
{
    if (!m_sideBar) {
        return;
    }
    const bool show = !m_sideBar->isVisible();
    m_sideBar->setVisible(show);
    if (!show) {
        return;
    }
    const QList<int> sizes = m_splitter->sizes();
    if (sizes.size() != 2 || sizes.at(0) >= 100) {
        return;
    }
    const int w = qMax(180, width() / 5);
    m_splitter->setSizes({ w, qMax(300, width() - w) });
}

void MainWindow::openShortcutsPanel()
{
    if (!m_shortcutsPanel) {
        return;
    }
    if (m_shortcutsPanel->isVisible()) {
        m_shortcutsPanel->closePanel();
        return;
    }
    if (m_searchPanel && m_searchPanel->isVisible()) {
        m_searchPanel->closePanel();
    }
    m_shortcutsPanel->open();
}

void MainWindow::onShortcutsChanged()
{
    applyShortcuts();
}

void MainWindow::applyShortcuts()
{
    qDeleteAll(m_shortcuts);
    m_shortcuts.clear();
    auto add = [this](Action action, std::function<void()> fn) {
        auto* sc = new QShortcut(actionKey(action), this);
        sc->setContext(Qt::WindowShortcut);
        connect(sc, &QShortcut::activated, this, [fn] { fn(); });
        m_shortcuts.append(sc);
    };
    add(Action::OpenFile, [this] { onOpenFileClicked(); });
    add(Action::OpenFolder, [this] { onOpenFolderClicked(); });
    add(Action::ToggleTree, [this] { toggleSidebar(); });
    add(Action::FindInFiles, [this] { openGlobalSearch(false); });
    add(Action::ReplaceInFiles, [this] { openGlobalSearch(true); });
    add(Action::ShowKeys, [this] { openShortcutsPanel(); });
    add(Action::NextTab, [this] { cycleTab(); });
    add(Action::QuickOpen, [this] { openQuickOpen(); });
    add(Action::Compare, [this] { openCompare(); });
    add(Action::NavBack, [this] { navigateBack(); });
    add(Action::NavForward, [this] { navigateForward(); });
}
