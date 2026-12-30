#include "MainWindow.h"

#include <QAction>
#include <QFileInfo>
#include <QMenu>
#include <QTreeWidgetItem>

#include "FileTree.h"
#include "core/ShellReveal.h"
#include "editor/ToolboxMenu.h"

void MainWindow::onTreeContextMenu(const QPoint& pos)
{
    QTreeWidgetItem* item = m_tree->itemAt(pos);
    if (!item) {
        return;
    }
    const QString path = item->data(0, Qt::UserRole).toString();
    if (path.isEmpty()) {
        return;
    }
    QMenu menu(this);
    QAction* openAct = menu.addAction(QStringLiteral("열기"));
    connect(openAct, &QAction::triggered, this,
            [this, path] { onTreeFileActivated(path); });
    QAction* revealAct = menu.addAction(QStringLiteral("탐색기에서 열기"));
    connect(revealAct, &QAction::triggered, this, [this, path] {
        if (!revealInFileManager(path)) {
            showToast(QStringLiteral("폴더를 열 수 없어요: %1").arg(path));
        }
    });
    menu.addSeparator();
    if (!QFileInfo(path).isDir()) {
        const bool isBase = m_compareBase == path;
        QAction* baseAct = menu.addAction(isBase
            ? QStringLiteral("비교 기준 해제")
            : QStringLiteral("비교 기준으로 선택"));
        connect(baseAct, &QAction::triggered, this,
                [this, path, isBase] {
                    setCompareBase(isBase ? QString() : path);
                });
        QAction* diffAct = menu.addAction(QStringLiteral("비교하기"));
        const bool canCompare = !m_compareBase.isEmpty()
            && m_compareBase != path && QFileInfo(m_compareBase).isFile();
        diffAct->setEnabled(canCompare);
        connect(diffAct, &QAction::triggered, this,
                [this, path] { openDiff(m_compareBase, path); });
        menu.addSeparator();
        addToolboxMenuItems(&menu, path, this,
                            [this](const QString& msg) { showToast(msg); });
    }
    menu.exec(m_tree->viewport()->mapToGlobal(pos));
}
