#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QTextBlock>
#include <QThread>
#include <cstdio>
#include <functional>

#include "core/Shortcuts.h"
#include "core/Theme.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"
#include "ui/DiffView.h"
#include "ui/MainWindow.h"
#include "ui/QuickOpenPanel.h"
#include "smoke_v12_data.h"

using namespace smokev12;
namespace {
bool waitFor(const std::function<bool()>& cond, int ms = 6000)
{
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 30);
        if (cond()) {
            return true;
        }
        QThread::msleep(10);
    }
    return cond();
}

bool saveShot(QWidget& w, const QString& path)
{
    QCoreApplication::processEvents();
    const QPixmap pm = w.grab();
    const bool ok = pm.save(path);
    std::printf("[SHOT] %s %s (%dx%d)\n", ok ? "ok" : "FAIL",
                path.toUtf8().constData(), pm.width(), pm.height());
    std::fflush(stdout);
    return ok;
}

void writeFile(const QString& path, const QString& text)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        return;
    }
    f.write(text.toUtf8());
}

}  // namespace

int main(int argc, char** argv)
{
    qputenv("RTL_EDITOR_NO_SESSION", "1");
    QApplication app(argc, argv);
    Theme::apply(app);
    resetActionKeys();
    const QString outDir = argc > 1 ? QString::fromLocal8Bit(argv[1])
        : QStringLiteral("sol_editor_v12_shots");
    QDir().mkpath(outDir);
    const QString workDir = outDir + QStringLiteral("/data");
    QDir().mkpath(workDir);
    writeFile(workDir + QStringLiteral("/top_v1.v"), kTopV1);
    writeFile(workDir + QStringLiteral("/top_v2.v"), kTopV2);
    writeFile(workDir + QStringLiteral("/hover_demo.v"), kHoverDemo);
    writeFile(workDir + QStringLiteral("/sub_ala.v"),
              QStringLiteral("module sub_ala (input clk);\nendmodule\n"));
    writeFile(workDir + QStringLiteral("/Makefile"),
              QStringLiteral("all:\n\t@echo ok\n"));

    MainWindow win;
    win.resize(1360, 840);
    win.show();
    waitFor([&] { return win.isVisible(); }, 1500);
    int ok = 0;

    win.openDiff(workDir + QStringLiteral("/top_v1.v"),
                 workDir + QStringLiteral("/top_v2.v"));
    waitFor([&] {
        return win.diffView()->isVisible() && win.diffView()->diffCount() > 0;
    }, 2500);
    win.diffView()->gotoNextDiff(true);
    QCoreApplication::processEvents();
    ok += saveShot(win, outDir + QStringLiteral("/sol_editor_v12_diff.png"));

    win.closeDiff();
    win.openFolder(workDir);
    waitFor([&] { return win.hasProjectIndex(); }, 3000);
    win.openFileAsync(workDir + QStringLiteral("/top_v2.v"));
    waitFor([&] {
        return win.tabCount() >= 1 && win.currentView()
            && !win.currentView()->editor()->toPlainText().isEmpty();
    }, 3000);
    win.openQuickOpen();
    QuickOpenPanel* qp = win.quickOpenPanel();
    waitFor([&] {
        return qp->resultCount() > 0
            || !qp->hintLabel()->text().contains(QStringLiteral("준비"));
    }, 4000);
    qp->field()->setText(QStringLiteral("topv"));
    waitFor([&] { return qp->resultCount() > 0; }, 1500);
    QLabel* toast = win.findChild<QLabel*>(QStringLiteral("toast"));
    waitFor([&] { return toast == nullptr || !toast->isVisible(); }, 3500);
    QCoreApplication::processEvents();
    ok += saveShot(win,
                   outDir + QStringLiteral("/sol_editor_v12_quickopen.png"));
    qp->closePanel();

    win.openFileAsync(workDir + QStringLiteral("/hover_demo.v"));
    waitFor([&] {
        return win.tabCount() >= 2 && win.currentView()
            && win.currentView()->editor()->toPlainText().contains(
                   QStringLiteral("16'h1F40"));
    }, 3000);
    EditorWidget* ed = win.currentView()->editor();
    int line = -1;
    int col = 0;
    for (QTextBlock b = ed->document()->begin(); b.isValid(); b = b.next()) {
        const int idx = int(b.text().indexOf(QStringLiteral("16'h1F40")));
        if (idx >= 0) {
            line = b.blockNumber();
            col = idx + 3;
            break;
        }
    }
    if (line >= 0) {
        ed->showHoverAt(line, col);
    }
    waitFor([&] { return toast == nullptr || !toast->isVisible(); }, 3500);
    if (line >= 0) {
        ed->showHoverAt(line, col);
    }
    for (int i = 0; i < 20; ++i) {
        QCoreApplication::processEvents();
        QThread::msleep(10);
    }
    ok += saveShot(win, outDir + QStringLiteral("/sol_editor_v12_hover.png"));
    std::printf("[SMOKE v1.2] shots_saved=%d/3\n", ok);
    return ok == 3 ? 0 : 1;
}
