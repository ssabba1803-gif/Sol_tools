#include "MainWindow.h"

#include <QLabel>
#include <QVBoxLayout>

#include "core/Theme.h"

QWidget* MainWindow::createWelcome()
{
    auto* w = new QWidget();
    w->setObjectName(QStringLiteral("welcomeBox"));
    auto* lay = new QVBoxLayout(w);
    lay->setAlignment(Qt::AlignCenter);
    lay->setSpacing(10);
    auto* logo = new QLabel(w);
    logo->setPixmap(Theme::appIcon().pixmap(72, 72));
    logo->setAlignment(Qt::AlignCenter);
    lay->addWidget(logo);
    auto* title = new QLabel(QStringLiteral("Sol Editor"), w);
    title->setObjectName(QStringLiteral("welcomeTitle"));
    title->setAlignment(Qt::AlignCenter);
    lay->addWidget(title);
    auto* sub = new QLabel(
        QStringLiteral("Verilog · SystemVerilog · Makefile · Markdown · "
                       ".sdc .xdc 를 위한 초경량 네이티브 에디터"), w);
    sub->setObjectName(QStringLiteral("welcomeSub"));
    sub->setAlignment(Qt::AlignCenter);
    lay->addWidget(sub);
    auto* keys = new QLabel(
        QStringLiteral("Ctrl+O 파일 열기 · Ctrl+Shift+O 폴더 열기 · "
                       "Ctrl+B 폴더 트리\n"
                       "Ctrl+S 저장 · Ctrl+W 탭 닫기 · Ctrl+Tab 다음 탭\n"
                       "Ctrl+F 찾기 · Ctrl+H 바꾸기 · F3 다음 일치 · "
                       "Ctrl+G 줄 이동\n"
                       "Ctrl+Shift+F 폴더 전체 찾기 · Ctrl+Shift+H 폴더 "
                       "전체 바꾸기\n"
                       "Alt+A RTL 자동 줄맞춤 · Ctrl+휠 확대/축소 · "
                       "F1 단축키 변경"), w);
    keys->setObjectName(QStringLiteral("welcomeKeys"));
    keys->setAlignment(Qt::AlignCenter);
    lay->addWidget(keys);
    return w;
}
