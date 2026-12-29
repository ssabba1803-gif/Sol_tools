#include <QAction>
#include <QApplication>
#include <QFileInfo>
#include <QMenu>
#include <QStringList>
#include <QSystemTrayIcon>
#include <QTimer>

#include <cstdio>

#include "core/Theme.h"
#include "ui/MainWindow.h"

namespace {
constexpr const char* kVersion = "1.2.0";

void printUsage()
{
    std::printf("Sol Editor %s — 경량 C++20/Qt6 RTL 코드 에디터\n\n",
                kVersion);
    std::printf("사용법: sol-editor [옵션] [파일 또는 폴더 ...]\n\n");
    std::printf("옵션:\n");
    std::printf("  -h, --help       이 도움말을 출력합니다\n");
    std::printf("  -v, --version    버전을 출력합니다\n");
    std::printf("  --self-test      창을 띄웠다가 바로 종료 (오프스크린 점검)\n\n");
    std::printf("지원 파일: .v .sv .vh .svh  Makefile/*.mk  .md  "
                ".txt .log .f .sdc .xdc\n");
    std::printf("단축키: F1 단축키 보기·변경 · Ctrl+O 파일 · "
                "Ctrl+Shift+O 폴더 · Ctrl+P 빠른 열기\n");
    std::printf("        F12 정의 이동 · Alt+←/→ 히스토리 · "
                "Ctrl+Shift+D 좌우 비교\n");
    std::printf("        Ctrl+F2/F2/Shift+F2 북마크 · Ctrl+/ 주석 · "
                "Ctrl+D 다음 단어\n");
    std::printf("        Alt+↑/↓ 줄 이동 · Shift+Alt+↑/↓ 줄 복제 · "
                "Ctrl+Shift+K 줄 삭제\n");
    std::printf("        Ctrl+Alt+↑/↓ 멀티 커서 추가 · Esc 해제 · "
                "Ctrl+B 폴더 트리\n");
    std::printf("        Ctrl+S 저장 · Ctrl+W 탭 닫기 · Ctrl+Tab 다음 탭\n");
    std::printf("        Ctrl+F 찾기 · Ctrl+H 바꾸기 · F3 다음 일치 · "
                "Ctrl+G 줄 이동\n");
    std::printf("        Ctrl+Shift+F 폴더 전체 찾기 · Ctrl+Shift+H "
                "폴더 전체 바꾸기\n");
    std::printf("        Alt+A RTL 자동 줄맞춤 · Ctrl+휠 확대/축소\n");
    std::printf("우측 상단 ≡ 메뉴: 파일/폴더 · 빠른 열기 · 비교 · 단축키 · "
                "toolbox 경로 · 도움말\n");
}

void setupTray(QApplication& app, MainWindow& win)
{
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        return;
    }
    auto* tray = new QSystemTrayIcon(Theme::appIcon(), &app);
    tray->setToolTip(QStringLiteral("Sol Editor"));
    auto* menu = new QMenu(&win);
    QAction* showAct = menu->addAction(QStringLiteral("열기"));
    QObject::connect(showAct, &QAction::triggered, &win, [&win] {
        win.showNormal();
        win.raise();
        win.activateWindow();
    });
    QAction* quitAct = menu->addAction(QStringLiteral("종료"));
    // Route tray quit through the window close path so maybeSave() and
    // session saving run exactly like closing the window.
    QObject::connect(quitAct, &QAction::triggered, &win, &QWidget::close);
    tray->setContextMenu(menu);
    QObject::connect(tray, &QSystemTrayIcon::activated, &win,
                     [&win](QSystemTrayIcon::ActivationReason reason) {
        const bool click = reason == QSystemTrayIcon::Trigger
            || reason == QSystemTrayIcon::DoubleClick;
        if (click) {
            win.showNormal();
            win.raise();
            win.activateWindow();
        }
    });
    tray->show();
}
}  // namespace

int main(int argc, char** argv)
{
    bool selfTest = false;
    QStringList files;
    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == QLatin1String("-h") || arg == QLatin1String("--help")) {
            printUsage();
            return 0;
        }
        if (arg == QLatin1String("-v") || arg == QLatin1String("--version")) {
            std::printf("Sol Editor %s\n", kVersion);
            return 0;
        }
        if (arg == QLatin1String("--self-test")) {
            selfTest = true;
            continue;
        }
        files << arg;
    }
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("ssabba1803"));
    app.setApplicationName(QStringLiteral("Sol Editor"));
    app.setApplicationVersion(QString::fromLatin1(kVersion));
    app.setDesktopFileName(QStringLiteral("sol-editor"));
    Theme::apply(app);
    MainWindow win;
    win.show();
    setupTray(app, win);
    for (const QString& f : files) {
        if (QFileInfo(f).isDir()) {
            win.openFolder(f);
        } else {
            win.openFileAsync(f);
        }
    }
    if (selfTest) {
        QTimer::singleShot(350, &app, &QCoreApplication::quit);
    }
    return app.exec();
}
