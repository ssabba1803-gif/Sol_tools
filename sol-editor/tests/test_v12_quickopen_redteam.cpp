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
class TestQuickopenRedteam : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void quickOpenEmptyFolder();
};
void TestQuickopenRedteam::initTestCase()
{
    Theme::apply(*qApp);
    resetActionKeys();
}
void TestQuickopenRedteam::quickOpenEmptyFolder()
{
    QTemporaryDir dir;
    MainWindow win;
    win.resize(1100, 720);
    win.show();
    QVERIFY(QTest::qWaitForWindowExposed(&win));
    win.openFolder(dir.path());
    win.openQuickOpen();
    QuickOpenPanel* p = win.quickOpenPanel();
    QVERIFY(p->isVisible());
    QTRY_VERIFY_WITH_TIMEOUT(
        p->hintLabel()->text().contains(QStringLiteral("파일이 없는 폴더")),
        4000);
    QCOMPARE(p->resultCount(), 0);
    p->field()->setText(QStringLiteral("abc"));
    QCOMPARE(p->resultCount(), 0);
    QTest::keyClick(p->field(), Qt::Key_Return);
    QVERIFY(p->isVisible());
    QVERIFY(win.tabCount() == 0);
    p->closePanel();
}
QTEST_MAIN(TestQuickopenRedteam)
#include "test_v12_quickopen_redteam.moc"
