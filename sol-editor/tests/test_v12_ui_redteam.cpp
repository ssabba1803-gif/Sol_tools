#include <QCoreApplication>
#include <QDir>
#include <QDropEvent>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QMimeData>
#include <QTemporaryDir>
#include <QTest>
#include <QTextBlock>
#include <QTextCursor>
#include <QUrl>
#include "core/Shortcuts.h"
#include "core/Theme.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"
#include "ui/DiffView.h"
#include "ui/MainWindow.h"
#include "ui/QuickOpenPanel.h"
namespace {
bool writeText(const QString& path, const QString& text)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        return false;
    }
    return f.write(text.toUtf8()) == text.toUtf8().size();
}
void putCursor(EditorWidget& ed, int line, int col)
{
    const QTextBlock blk = ed.document()->findBlockByNumber(line);
    QTextCursor c(ed.document());
    c.setPosition(blk.position() + qMin(col, int(blk.text().size())));
    ed.setTextCursor(c);
}
}  // namespace
class TestV12RedTeam : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void diffInvalidBinaryAndDrop();
    void liveDeleteAndRecreate();
    void hoverBookmarkEdges();
};
void TestV12RedTeam::initTestCase()
{
    Theme::apply(*qApp);
    resetActionKeys();
}
void TestV12RedTeam::diffInvalidBinaryAndDrop()
{
    QTemporaryDir dir;
    const QString a = dir.filePath(QStringLiteral("a.v"));
    const QString b = dir.filePath(QStringLiteral("b.v"));
    const QString png = dir.filePath(QStringLiteral("logo.png"));
    QVERIFY(writeText(a, QStringLiteral("one\ntwo\n")));
    QVERIFY(writeText(b, QStringLiteral("one\nthree\n")));
    QVERIFY(writeText(png, QStringLiteral("not really png")));
    MainWindow win;
    win.resize(1100, 720);
    win.show();
    QVERIFY(QTest::qWaitForWindowExposed(&win));
    QVERIFY(!win.openDiff(QString(), b));
    QVERIFY(!win.openDiff(dir.path(), b));
    QVERIFY(win.openDiff(a, png));
    QTRY_VERIFY(win.diffView()->rightPane()->isBinary());
    QVERIFY(win.diffView()->rightPane()->isReadOnly());
    QVERIFY(win.openDiff(a, b));
    QMimeData mime;
    mime.setUrls({ QUrl::fromLocalFile(a), QUrl::fromLocalFile(b) });
    QDropEvent drop(QPointF(120, 120), Qt::CopyAction, &mime,
                    Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&win, &drop);
    QCOMPARE(win.diffView()->leftPath(), QFileInfo(a).absoluteFilePath());
    QCOMPARE(win.diffView()->rightPath(), QFileInfo(b).absoluteFilePath());
    win.closeDiff();
    QVERIFY(!win.diffView()->isVisible());
}
void TestV12RedTeam::liveDeleteAndRecreate()
{
    QTemporaryDir dir;
    const QString a = dir.filePath(QStringLiteral("x.v"));
    const QString b = dir.filePath(QStringLiteral("y.v"));
    QVERIFY(writeText(a, QStringLiteral("one\ntwo\n")));
    QVERIFY(writeText(b, QStringLiteral("one\ntwo\n")));
    MainWindow win;
    win.resize(1100, 720);
    win.show();
    QVERIFY(QTest::qWaitForWindowExposed(&win));
    QVERIFY(win.openDiff(a, b));
    DiffView* dv = win.diffView();
    QCOMPARE(dv->diffCount(), 0);
    QVERIFY(QFile::remove(b));
    QTRY_VERIFY_WITH_TIMEOUT(dv->rightPane()->isBinary(), 4000);
    QVERIFY(dv->rightPane()->isReadOnly());
    QVERIFY(writeText(b, QStringLiteral("one\nchanged\n")));
    QTRY_VERIFY_WITH_TIMEOUT(dv->rightPane()->toPlainText().contains(
        QStringLiteral("changed")), 4000);
    QTRY_COMPARE_WITH_TIMEOUT(dv->diffCount(), 1, 2000);
}
void TestV12RedTeam::hoverBookmarkEdges()
{
    EditorWidget ed;
    ed.resize(700, 460);
    ed.show();
    ed.setLoadedText(QStringLiteral("a\nb\n"), false, TextEncoding::Utf8);
    ed.setBookmarks({ -5, 1, 99 });
    QCOMPARE(ed.bookmarks(), QVector<int>({ 1 }));
    putCursor(ed, 0, 0);
    QTest::keyClick(&ed, Qt::Key_F2);
    QCOMPARE(ed.cursorLine(), 1);
    ed.setLoadedText(QStringLiteral("localparam K = 4;"), false,
                     TextEncoding::Utf8);
    QCOMPARE(ed.bookmarks(), QVector<int>());
    ed.showHoverAt(0, 11);
    QVERIFY(ed.hoverVisible());
    QVERIFY(ed.hoverText().contains(QStringLiteral("4")));
    ed.setLoadedText(QStringLiteral("localparam K = 8;"), false,
                     TextEncoding::Utf8);
    QVERIFY(!ed.hoverVisible());
    ed.showHoverAt(0, 11);
    QVERIFY(ed.hoverText().contains(QStringLiteral("8")));
    ed.showHoverAt(42, 0);
    QVERIFY(!ed.hoverVisible());
    ed.showHoverAt(-1, 0);
    QVERIFY(!ed.hoverVisible());
    ed.showHoverAt(0, 9999);
    QVERIFY(!ed.hoverVisible());
    // Ctrl+D on whitespace / no token does nothing harmful.
    ed.setLoadedText(QStringLiteral("   "), false, TextEncoding::Utf8);
    putCursor(ed, 0, 0);
    QTest::keyClick(&ed, Qt::Key_D, Qt::ControlModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("   "));
    QCOMPARE(ed.multiCursorCount(), 1);
}
QTEST_MAIN(TestV12RedTeam)
#include "test_v12_ui_redteam.moc"
