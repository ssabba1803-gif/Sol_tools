#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QStackedWidget>

#include "DiffView.h"
#include "FileTree.h"
#include "GlobalSearchPanel.h"
#include "MainWindow.h"
#include "QuickOpenPanel.h"
#include "ShortcutsPanel.h"
#include "core/FileKinds.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"

bool MainWindow::openDiff(const QString& left, const QString& right)
{
    if (!m_diffView || left.isEmpty() || right.isEmpty()) {
        return false;
    }
    const QFileInfo li(left);
    const QFileInfo ri(right);
    if (!li.isFile() || !ri.isFile()) {
        showToast(QStringLiteral("비교할 파일 두 개가 필요합니다."));
        return false;
    }
    const QString lp = li.absoluteFilePath();
    const QString rp = ri.absoluteFilePath();
    if (lp == rp) {
        showToast(QStringLiteral("같은 파일끼리는 비교할 수 없습니다."));
        return false;
    }
    if (m_shortcutsPanel && m_shortcutsPanel->isVisible()) {
        m_shortcutsPanel->closePanel();
    }
    if (m_searchPanel && m_searchPanel->isVisible()) {
        m_searchPanel->closePanel();
    }
    if (m_quickOpen && m_quickOpen->isVisible()) {
        m_quickOpen->closePanel();
    }
    m_diffView->leftPane()->setModuleSources(m_moduleSources);
    m_diffView->rightPane()->setModuleSources(m_moduleSources);
    m_diffView->openPair(lp, rp);
    m_bodyStack->setCurrentWidget(m_diffView);
    updateWindowTitle();
    updatePathLabel();
    return true;
}

void MainWindow::closeDiff()
{
    if (!m_bodyStack || m_bodyStack->currentWidget() != m_diffView) {
        return;
    }
    const bool hasTabs = m_tabPages && m_tabPages->count() > 0;
    QWidget* target = hasTabs ? static_cast<QWidget*>(m_tabPages) : m_welcome;
    m_bodyStack->setCurrentWidget(target);
    CodeView* v = hasTabs ? currentView() : nullptr;
    if (v) {
        v->editor()->setFocus();
    }
    updateWindowTitle();
    updatePathLabel();
}

void MainWindow::setCompareBase(const QString& path)
{
    m_compareBase = path;
    const QString msg = path.isEmpty()
        ? QStringLiteral("비교 기준을 해제했습니다.")
        : QStringLiteral("비교 기준: %1").arg(QFileInfo(path).fileName());
    showToast(msg);
}

void MainWindow::openCompare()
{
    CodeView* view = currentView();
    const QString cur = view ? view->editor()->filePath() : QString();
    const bool haveBase = !m_compareBase.isEmpty();
    const bool curOther = !cur.isEmpty() && cur != m_compareBase;
    if (haveBase && curOther) {
        openDiff(m_compareBase, cur);
        return;
    }
    const QString first = haveBase ? m_compareBase : cur;
    if (first.isEmpty()) {
        showToast(QStringLiteral(
            "먼저 파일을 열거나 트리에서 비교 기준을 선택하세요."));
        return;
    }
    QString start = QFileInfo(first).absolutePath();
    if (!QFileInfo::exists(start)) {
        start = QDir::homePath();
    }
    const QString chosen = QFileDialog::getOpenFileName(
        this, QStringLiteral("비교할 파일 선택"), start, fileDialogFilter());
    if (chosen.isEmpty()) {
        return;
    }
    openDiff(first, chosen);
}
