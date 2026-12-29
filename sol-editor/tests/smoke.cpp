#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QLabel>
#include <QLineEdit>
#include <QThread>
#include <QTreeWidget>
#include <cstdio>
#include <functional>

#include "core/Shortcuts.h"
#include "core/Theme.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"
#include "ui/GlobalSearchPanel.h"
#include "ui/FileTree.h"
#include "ui/MainWindow.h"
#include "ui/ShortcutsPanel.h"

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

int lineContaining(EditorWidget* ed, const QString& needle)
{
    for (QTextBlock b = ed->document()->begin(); b.isValid(); b = b.next()) {
        if (b.text().contains(needle)) {
            return b.blockNumber() + 1;
        }
    }
    return 1;
}
}  // namespace

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    Theme::apply(app);
    resetActionKeys();
    const QString outDir = argc > 1 ? QString::fromLocal8Bit(argv[1])
        : QStringLiteral("sol_editor_smoke_out");
    QDir().mkpath(outDir);
    const QString dataDir =
        QDir(QStringLiteral(RTL_SOURCE_DIR "/tests/data")).absolutePath();

    MainWindow win;
    win.resize(1360, 840);
    win.show();
    waitFor([&] { return win.isVisible(); }, 1500);
    win.openFolder(dataDir);
    waitFor([&] { return win.tree() && win.tree()->topLevelItemCount() > 0; });
    win.openFileAsync(dataDir + QStringLiteral("/sample.v"));
    waitFor([&] {
        return win.tabCount() == 1 && win.currentView()
            && !win.currentView()->editor()->toPlainText().isEmpty();
    });
    CodeView* view = win.currentView();
    EditorWidget* ed = view->editor();
    waitFor([&] { return !ed->occurrences(QStringLiteral("state")).isEmpty(); },
            3000);
    QElapsedTimer toastWait;
    toastWait.start();
    while (toastWait.elapsed() < 2800) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 30);
        QThread::msleep(10);
    }
    ed->setTokenHighlight(QStringLiteral("state"));
    ed->goToLine(lineContaining(ed, QStringLiteral("assign ready =")));
    const int blockLine =
        lineContaining(ed, QStringLiteral("assign ready =")) - 1;
    ed->selectColumnBlock(blockLine, 12, blockLine + 2);
    QCoreApplication::processEvents();
    int okCount = 0;
    okCount += saveShot(win, outDir + QStringLiteral("/sol_editor_main.png"));

    ed->clearMultiCursor();
    win.openShortcutsPanel();
    waitFor([&] { return win.shortcutsPanel()->isVisible(); }, 1500);
    okCount += saveShot(win,
                        outDir + QStringLiteral("/sol_editor_shortcuts.png"));
    win.shortcutsPanel()->closePanel();

    win.openGlobalSearch(false);
    auto* field = win.searchPanel()->findChild<QLineEdit*>(
        QStringLiteral("globalFindField"));
    field->setText(QStringLiteral("clk"));
    waitFor([&] {
        return win.searchPanel()->isVisible()
            && win.searchPanel()->results()->topLevelItemCount() > 0
            && !win.searchPanel()->statusLabel()->text().contains(
                   QStringLiteral("검색 중"));
    }, 4000);
    okCount += saveShot(win,
                        outDir + QStringLiteral("/sol_editor_search.png"));
    std::printf("[SMOKE] shots_saved=%d/3\n", okCount);
    return okCount == 3 ? 0 : 1;
}
