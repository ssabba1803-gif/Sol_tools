#include <QApplication>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>
#include <QTextCursor>
#include <QTreeWidget>

#include "core/Shortcuts.h"
#include "core/TextIo.h"
#include "core/Theme.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"
#include "ui/FileTree.h"
#include "ui/GlobalSearchPanel.h"
#include "ui/MainWindow.h"

namespace {
bool writeFile(const QString& path, const QByteArray& data)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        return false;
    }
    return f.write(data) == data.size();
}
QString readText(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        return QString();
    }
    return QString::fromUtf8(f.readAll());
}
}  // namespace

class TestSearchUi : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void globalSearchAndJump();
    void globalReplace();
};

void TestSearchUi::initTestCase()
{
    Theme::apply(*qApp);
    resetActionKeys();
}

void TestSearchUi::globalSearchAndJump()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString a = dir.filePath(QStringLiteral("a.v"));
    QVERIFY(writeFile(a, QByteArray(
        "module top;\nwire clk; // CLK\nendmodule\n")));
    QVERIFY(writeFile(dir.filePath(QStringLiteral("b.v")),
                      QByteArray("assign clk = 1;\n")));
    QVERIFY(writeFile(dir.filePath(QStringLiteral("deck.pptx")),
                      QByteArray("PK\x03\x04clk", 7)));
    MainWindow win; win.resize(1200, 760); win.show();
    QVERIFY(QTest::qWaitForWindowExposed(&win));
    win.openFolder(dir.path());
    QTRY_VERIFY_WITH_TIMEOUT(win.tree()->topLevelItemCount() >= 3, 3000);
    win.openGlobalSearch(false);
    GlobalSearchPanel* panel = win.searchPanel();
    QVERIFY(panel->isVisible());
    auto* field = panel->findChild<QLineEdit*>("globalFindField");
    QVERIFY(field != nullptr);
    field->setText(QStringLiteral("clk"));
    QTRY_COMPARE_WITH_TIMEOUT(panel->results()->topLevelItemCount(), 2, 3000);
    const QString status = panel->statusLabel()->text();
    QVERIFY(status.contains(QStringLiteral("파일 2곳")));
    QVERIFY(status.contains(QStringLiteral("일치 3곳")));
    QVERIFY(status.contains(QStringLiteral("건너뜀")));
    QTreeWidget* tree = panel->results();
    QTreeWidgetItem* aItem = nullptr;
    for (int i = 0; i < tree->topLevelItemCount(); ++i) {
        QTreeWidgetItem* it = tree->topLevelItem(i);
        if (it->text(0).endsWith(QStringLiteral("a.v"))) {
            aItem = it;
        }
    }
    QVERIFY(aItem != nullptr);
    QVERIFY(aItem->childCount() >= 1);
    QTreeWidgetItem* child = aItem->child(0);
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {},
                      tree->visualItemRect(child).center());
    QTRY_COMPARE_WITH_TIMEOUT(win.tabCount(), 1, 3000);
    QTRY_VERIFY_WITH_TIMEOUT(win.currentView() != nullptr, 3000);
    QTRY_COMPARE_WITH_TIMEOUT(
        win.currentView()->editor()->textCursor().selectedText(),
        QStringLiteral("clk"), 3000);
    QCOMPARE(win.currentView()->editor()->filePath(), a);
}

void TestSearchUi::globalReplace()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString a = dir.filePath(QStringLiteral("a.v"));
    const QString b = dir.filePath(QStringLiteral("b.v"));
    QVERIFY(writeFile(a, QByteArray("wire clk;\n")));
    QVERIFY(writeFile(b, QByteArray("assign clk = 1;\n")));
    MainWindow win; win.resize(1200, 760); win.show();
    QVERIFY(QTest::qWaitForWindowExposed(&win));
    win.openFolder(dir.path());
    win.openFileAsync(a);
    QTRY_COMPARE_WITH_TIMEOUT(win.tabCount(), 1, 3000);
    QTRY_VERIFY_WITH_TIMEOUT(win.currentView() != nullptr, 2000);
    win.openGlobalSearch(true);
    GlobalSearchPanel* panel = win.searchPanel();
    QVERIFY(panel->isVisible());
    panel->findChild<QLineEdit*>("globalFindField")
        ->setText(QStringLiteral("clk"));
    panel->findChild<QLineEdit*>("globalReplaceField")
        ->setText(QStringLiteral("CLK_NEW"));
    QTRY_COMPARE_WITH_TIMEOUT(panel->results()->topLevelItemCount(), 2, 3000);
    for (int i = 0; i < panel->results()->topLevelItemCount(); ++i) {
        QTreeWidgetItem* it = panel->results()->topLevelItem(i);
        QVERIFY(it->flags() & Qt::ItemIsUserCheckable);
        QCOMPARE(it->checkState(0), Qt::Checked);
    }
    QPushButton* replaceBtn = nullptr;
    for (QPushButton* btn : panel->findChildren<QPushButton*>()) {
        if (btn->text() == QStringLiteral("선택 바꾸기")) {
            replaceBtn = btn;
        }
    }
    QVERIFY(replaceBtn != nullptr);
    replaceBtn->click();
    QCoreApplication::processEvents();
    QVERIFY(panel->statusLabel()->text().contains(
        QStringLiteral("파일 1개 저장")));
    QTRY_VERIFY_WITH_TIMEOUT(
        readText(b).contains(QStringLiteral("CLK_NEW")), 3000);
    QVERIFY(readText(a).contains(QStringLiteral("clk")));
    EditorWidget* ed = win.currentView()->editor();
    QVERIFY(ed->toPlainText().contains(QStringLiteral("CLK_NEW")));
    QVERIFY(ed->document()->isModified());
    QTest::keyClick(ed, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(ed->toPlainText(), QStringLiteral("wire clk;\n"));
}

QTEST_MAIN(TestSearchUi)
#include "test_search_ui.moc"
