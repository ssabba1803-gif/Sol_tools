#include "MainWindow.h"

#include <QFileInfo>
#include <QTextDocument>
#include <QStackedWidget>
#include <QTabBar>

#include "TabBar.h"
#include "core/FileKinds.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"

namespace {
// Tabs are identified by canonical path so symlinks/relative spellings of
// the same file reuse one tab.
QString tabKey(const QString& path)
{
    if (path.isEmpty()) {
        return path;
    }
    const QString canon = QFileInfo(path).canonicalFilePath();
    return canon.isEmpty() ? QFileInfo(path).absoluteFilePath() : canon;
}
}  // namespace

CodeView* MainWindow::currentView() const
{
    if (!m_bodyStack || m_bodyStack->currentWidget() != m_tabPages) {
        return nullptr;
    }
    return qobject_cast<CodeView*>(m_tabPages->currentWidget());
}

CodeView* MainWindow::viewAt(int index) const
{
    if (!m_tabPages) {
        return nullptr;
    }
    return qobject_cast<CodeView*>(m_tabPages->widget(index));
}

int MainWindow::tabCount() const
{
    return m_tabBar ? m_tabBar->count() : 0;
}

int MainWindow::indexOfView(CodeView* view) const
{
    return m_tabPages ? m_tabPages->indexOf(view) : -1;
}

int MainWindow::findTabByPath(const QString& path) const
{
    const QString key = tabKey(path);
    const int n = tabCount();
    for (int i = 0; i < n; ++i) {
        CodeView* v = viewAt(i);
        if (v && tabKey(v->editor()->filePath()) == key) {
            return i;
        }
    }
    return -1;
}

void MainWindow::openFileAsync(const QString& path)
{
    const QString abs = tabKey(path);
    const int existing = findTabByPath(abs);
    if (existing >= 0) {
        activateTab(existing);
        return;
    }
    if (m_loadQueue.contains(abs)) {
        return;
    }
    m_loadQueue.append(abs);
    if (!m_loader->isBusy()) {
        loadNextQueued();
    }
}

CodeView* MainWindow::createViewForFile(const QString& path)
{
    auto* view = new CodeView();
    view->editor()->setFilePath(path);
    view->editor()->setDocumentInfo(path, detectKind(path));
    view->editor()->setModuleSources(m_moduleSources);
    wireView(view);
    return view;
}

void MainWindow::wireView(CodeView* view)
{
    connect(view, &CodeView::saveRequested, this, &MainWindow::onSaveClicked);
    connect(view, &CodeView::closeRequested, this, [this, view] {
        onTabCloseRequested(indexOfView(view));
    });
    EditorWidget* ed = view->editor();
    connect(ed, &EditorWidget::noticeRequested, this,
            &MainWindow::showToast);
    connect(ed, &EditorWidget::definitionRequested, this,
            [this, view](const QString& token, int line, int col, int len) {
                onDefinitionRequested(view, token, line, col, len);
            });
    connect(ed->document(), &QTextDocument::modificationChanged, this,
            [this, view](bool) {
                updateTabTitle(view);
                if (currentView() == view) {
                    updateWindowTitle();
                }
            });
}

void MainWindow::addView(CodeView* view, const QString&)
{
    const int idx = m_tabPages->addWidget(view);
    m_tabBar->blockSignals(true);
    m_tabBar->addTab(QString());
    m_tabBar->blockSignals(false);
    updateTabTitle(view);
    m_tabBar->blockSignals(true);
    m_tabBar->setCurrentIndex(idx);
    m_tabBar->blockSignals(false);
    m_tabPages->setCurrentIndex(idx);
    m_bodyStack->setCurrentWidget(m_tabPages);
    updateWindowTitle();
    updatePathLabel();
    view->editor()->setFocus();
    emit fileLoaded(view->editor()->filePath());
    applyPendingJump(view->editor()->filePath());
    applyRestoreToView(view);
    updateTitleRow();
}

void MainWindow::updateTabTitle(CodeView* view)
{
    const int idx = indexOfView(view);
    if (idx < 0) {
        return;
    }
    EditorWidget* ed = view->editor();
    const QString path = ed->filePath();
    const QString name = path.isEmpty()
        ? QStringLiteral("제목 없음")
        : QFileInfo(path).fileName();
    const bool dirty = ed->document()->isModified();
    const QString suffix = dirty ? QStringLiteral(" *") : QString();
    m_tabBar->setTabText(idx, name + suffix);
    m_tabBar->setTabToolTip(idx, path);
}
