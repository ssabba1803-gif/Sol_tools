#include <QAction>
#include <QCoreApplication>
#include <QMenu>
#include <QMessageBox>
#include <QToolButton>

#include "MainWindow.h"
#include "TitleBar.h"
#include "core/ContextMenuReg.h"
#include "core/Shortcuts.h"
#include "editor/ToolboxMenu.h"

void MainWindow::showMainMenu()
{
    QMenu menu(this);
    QAction* openFile = menu.addAction(
        QStringLiteral("파일 열기\t%1").arg(actionKeyText(Action::OpenFile)));
    connect(openFile, &QAction::triggered, this,
            &MainWindow::onOpenFileClicked);
    QAction* openFolder = menu.addAction(
        QStringLiteral("폴더 열기\t%1")
            .arg(actionKeyText(Action::OpenFolder)));
    connect(openFolder, &QAction::triggered, this,
            &MainWindow::onOpenFolderClicked);
    QAction* treeAct = menu.addAction(
        QStringLiteral("탐색기 트리 토글\t%1")
            .arg(actionKeyText(Action::ToggleTree)));
    connect(treeAct, &QAction::triggered, this, &MainWindow::toggleSidebar);
    menu.addSeparator();
    QAction* quick = menu.addAction(
        QStringLiteral("빠른 열기\t%1").arg(actionKeyText(Action::QuickOpen)));
    connect(quick, &QAction::triggered, this, &MainWindow::openQuickOpen);
    QAction* cmp = menu.addAction(
        QStringLiteral("비교 열기\t%1").arg(actionKeyText(Action::Compare)));
    connect(cmp, &QAction::triggered, this, &MainWindow::openCompare);
    menu.addSeparator();
    QAction* keys = menu.addAction(
        QStringLiteral("단축키 설정\t%1").arg(actionKeyText(Action::ShowKeys)));
    connect(keys, &QAction::triggered, this,
            &MainWindow::openShortcutsPanel);
    addToolboxMenuItems(&menu, QString(), this,
                        [this](const QString& msg) { showToast(msg); });
    menu.addSeparator();
#ifdef Q_OS_WIN
    const bool regged = contextMenuRegistered();
    QAction* shellAct = menu.addAction(
        regged ? QStringLiteral("Windows 탐색기 우클릭 등록 해제")
               : QStringLiteral("Windows 탐색기 우클릭 등록"));
    connect(shellAct, &QAction::triggered, this, [this] {
        const bool enable = !contextMenuRegistered();
        const QString exe = QCoreApplication::applicationFilePath();
        const QString icon = QCoreApplication::applicationDirPath()
            + QStringLiteral("/icons/sol_editor.ico");
        QString err;
        if (setContextMenuRegistered(enable, exe, icon, &err)) {
            showToast(enable ? QStringLiteral("탐색기 우클릭 등록됨")
                             : QStringLiteral("탐색기 우클릭 해제됨"));
            return;
        }
        showToast(QStringLiteral("우클릭 메뉴 실패: %1").arg(err));
    });
#endif
    if (menu.actions().size() > 0) {
        menu.addSeparator();
    }
    QAction* help = menu.addAction(QStringLiteral("도움말"));
    connect(help, &QAction::triggered, this, [this] {
        QMessageBox::information(
            this, QStringLiteral("Sol Editor 도움말"),
            QStringLiteral(
                "Sol Editor 1.2 — 경량 C++20/Qt6 RTL 코드 에디터\n\n"
                "≡ 메뉴: 파일/폴더 열기 · 빠른 열기(Ctrl+P) · "
                "비교(Ctrl+Shift+D)\n"
                "단축키 설정(F1) · verilog-toolbox 경로\n"
                "F12 정의 이동 · Alt+←/→ 히스토리 · "
                "Ctrl+F2/F2/Shift+F2 북마크\n"
                "멀티 커서: Ctrl+Alt+↑/↓ · Shift+Alt+드래그 · "
                "휠 가운데 드래그\n"
                "편집: Ctrl+/ 주석 · Ctrl+D 다음 단어 선택 · "
                "Alt+↑/↓ 줄 이동 · Shift+Alt+↑/↓ 복제 · "
                "Ctrl+Shift+K 줄 삭제"));
    });
    QToolButton* btn = findChild<QToolButton*>(QStringLiteral("menuBtn"));
    const QPoint at = btn ? btn->mapToGlobal(QPoint(0, btn->height()))
                          : QPoint(width() - 160, 32);
    menu.exec(at);
}
