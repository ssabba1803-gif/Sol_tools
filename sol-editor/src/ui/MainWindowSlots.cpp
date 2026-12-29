#include "MainWindow.h"

#include <QFileInfo>
#include <QLabel>
#include <QStackedWidget>
#include <QTabBar>
#include <QTimer>

#include "TabBar.h"
#include "TitleBar.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"

void MainWindow::onTabCurrentChanged(int index)
{
    if (index >= 0 && index < m_tabPages->count()) {
        m_tabPages->setCurrentIndex(index);
        m_bodyStack->setCurrentWidget(m_tabPages);
    }
    updateWindowTitle();
    updatePathLabel();
    CodeView* view = currentView();
    if (view) {
        view->editor()->setFocus();
    }
}

void MainWindow::updateWindowTitle()
{
    CodeView* view = currentView();
    if (!view) {
        setWindowTitle(QStringLiteral("Sol Editor"));
        updatePathLabel();
        return;
    }
    EditorWidget* ed = view->editor();
    const QString path = ed->filePath();
    const QString name = path.isEmpty()
        ? QStringLiteral("제목 없음")
        : QFileInfo(path).fileName();
    const bool dirty = ed->document()->isModified();
    setWindowTitle(QStringLiteral("%1%2 — Sol Editor")
                       .arg(name, dirty ? QStringLiteral(" *") : QString()));
    updatePathLabel();
}

void MainWindow::updatePathLabel()
{
    if (!m_titleBar) {
        return;
    }
    CodeView* view = currentView();
    if (!view) {
        m_titleBar->setPath(QString(), false);
        return;
    }
    EditorWidget* ed = view->editor();
    m_titleBar->setPath(ed->filePath(), ed->document()->isModified());
}

void MainWindow::showToast(const QString& message)
{
    if (!m_toast) {
        return;
    }
    m_toast->setText(message);
    positionToast();
    m_toast->show();
    m_toast->raise();
    m_toastTimer->start(2600);
}

void MainWindow::onToastTimeout()
{
    if (m_toast) {
        m_toast->hide();
    }
}

void MainWindow::positionToast()
{
    if (!m_toast || !m_frame) {
        return;
    }
    m_toast->adjustSize();
    const int x = (m_frame->width() - m_toast->width()) / 2;
    const int y = m_frame->height() - m_toast->height() - 20;
    m_toast->move(qMax(0, x), qMax(0, y));
}
