#include <QFileInfo>
#include <QStackedWidget>

#include "DiffView.h"
#include "FileTree.h"
#include "MainWindow.h"
#include "core/ProjectIndexService.h"
#include "core/VerilogDecl.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"

NavLoc MainWindow::currentNavLoc() const
{
    NavLoc loc;
    CodeView* v = currentView();
    if (!v) {
        return loc;
    }
    EditorWidget* ed = v->editor();
    loc.path = ed->filePath();
    loc.line = ed->cursorLine();
    loc.col = ed->cursorColumn();
    return loc;
}

void MainWindow::pushNav(const NavLoc& loc)
{
    if (!loc.path.isEmpty()) {
        m_nav.push(loc);
    }
}

void MainWindow::onDefinitionRequested(CodeView* view, const QString& token,
                                       int line, int col, int len)
{
    Q_UNUSED(len);
    if (!view || token.isEmpty()) {
        return;
    }
    EditorWidget* ed = view->editor();
    const QString path = ed->filePath();
    const DeclPos cur = VerilogDecl::findDefinition(ed->toPlainText(), token);
    const bool samePos = cur.ok() && cur.line == line && cur.col == col;
    const bool localHit = cur.ok() && !samePos;
    if (localHit) {
        pushNav(currentNavLoc());
        ed->selectRange(cur.line, cur.col, qMax(cur.len, 1));
        ed->setFocus();
        showToast(QStringLiteral("정의로 이동: %1 (줄 %2)")
                      .arg(token).arg(cur.line + 1));
        return;
    }
    if (!m_projectIndex) {
        showToast(QStringLiteral("폴더 인덱스 준비 중입니다…"));
        return;
    }
    const auto it = m_projectIndex->defs.constFind(token);
    if (it == m_projectIndex->defs.constEnd()) {
        showToast(QStringLiteral("정의를 찾지 못했습니다: %1").arg(token));
        return;
    }
    const IndexedDef& d = it.value();
    const bool here = cur.ok() && d.path == path && d.line == cur.line
        && d.col == cur.col;
    if (here) {
        showToast(QStringLiteral("현재 위치가 정의입니다: %1").arg(token));
        return;
    }
    pushNav(currentNavLoc());
    onJumpRequested(d.path, d.line + 1, d.col, qMax(d.len, 1));
}

void MainWindow::navigateBack()
{
    if (!m_nav.canBack()) {
        showToast(QStringLiteral("이전 위치가 없습니다."));
        return;
    }
    const NavLoc target = m_nav.back(currentNavLoc());
    applyNavLoc(target);
}

void MainWindow::navigateForward()
{
    if (!m_nav.canForward()) {
        showToast(QStringLiteral("다음 위치가 없습니다."));
        return;
    }
    const NavLoc target = m_nav.forward(currentNavLoc());
    applyNavLoc(target);
}

void MainWindow::applyNavLoc(const NavLoc& loc)
{
    if (loc.path.isEmpty()) {
        return;
    }
    onJumpRequested(loc.path, loc.line + 1, loc.col, qMax(loc.len, 0));
}

void MainWindow::startProjectIndex(const QString& root)
{
    m_projectIndex.reset();
    m_moduleSources.reset();
    const bool usable = !root.isEmpty() && m_symbolService != nullptr;
    if (usable) {
        m_symbolService->build(root);
    }
}

void MainWindow::onProjectIndexed(const QString& root,
                                  std::shared_ptr<ProjectIndex> index)
{
    const QString curRoot = m_tree ? m_tree->rootFolder() : QString();
    if (root != curRoot) {
        return;
    }
    m_projectIndex = std::move(index);
    broadcastModuleSources();
    emit projectIndexReady();
}

void MainWindow::broadcastModuleSources()
{
    m_moduleSources = m_projectIndex
        ? std::make_shared<QHash<QString, QString>>(
              m_projectIndex->moduleTexts)
        : nullptr;
    const int n = tabCount();
    for (int i = 0; i < n; ++i) {
        CodeView* v = viewAt(i);
        if (v) {
            v->editor()->setModuleSources(m_moduleSources);
        }
    }
    if (m_diffView) {
        m_diffView->leftPane()->setModuleSources(m_moduleSources);
        m_diffView->rightPane()->setModuleSources(m_moduleSources);
    }
}
