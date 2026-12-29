#include "MainWindow.h"

#include <QFileInfo>
#include <QMessageBox>
#include <QStackedWidget>
#include <QTabBar>

#include "TabBar.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"

void MainWindow::onSaveClicked()
{
    saveView(currentView());
}

bool MainWindow::maybeSave(CodeView* view)
{
    if (!view || !view->editor()->document()->isModified()) {
        return true;
    }
    const QString path = view->editor()->filePath();
    const QString name = path.isEmpty()
        ? QStringLiteral("제목 없음")
        : QFileInfo(path).fileName();
    const auto answer = QMessageBox::warning(
        this, QStringLiteral("저장하지 않은 변경"),
        QStringLiteral("‘%1’ 파일의 변경 내용을 저장할까요?").arg(name),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);
    if (answer == QMessageBox::Cancel) {
        return false;
    }
    if (answer == QMessageBox::Save) {
        return saveView(view);
    }
    return true;
}

void MainWindow::onTabCloseRequested(int index)
{
    CodeView* view = viewAt(index);
    if (!view) {
        return;
    }
    if (!maybeSave(view)) {
        return;
    }
    m_tabBar->blockSignals(true);
    m_tabBar->removeTab(index);
    m_tabBar->blockSignals(false);
    m_tabPages->removeWidget(view);
    view->deleteLater();
    if (m_tabPages->count() == 0) {
        m_bodyStack->setCurrentWidget(m_welcome);
        updateWindowTitle();
        updatePathLabel();
        updateTitleRow();
        return;
    }
    int next = m_tabBar->currentIndex();
    if (next < 0) {
        next = qBound(0, index, m_tabBar->count() - 1);
    }
    m_tabBar->blockSignals(true);
    m_tabBar->setCurrentIndex(next);
    m_tabBar->blockSignals(false);
    m_tabPages->setCurrentIndex(next);
    m_bodyStack->setCurrentWidget(m_tabPages);
    onTabCurrentChanged(next);
}

void MainWindow::activateTab(int index)
{
    if (index < 0 || index >= m_tabBar->count()) {
        return;
    }
    m_tabBar->setCurrentIndex(index);
    onTabCurrentChanged(index);
}

void MainWindow::cycleTab()
{
    const int n = tabCount();
    if (n <= 1) {
        return;
    }
    const int cur = m_tabBar->currentIndex();
    activateTab((cur + 1) % n);
}
