#include <QLineEdit>
#include <QPushButton>
#include <QTest>
#include <QToolButton>
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"
#include "editor/FindBar.h"
#include "editor/GotoBar.h"

namespace {
QToolButton* buttonWithText(FindBar* bar, const QString& text)
{
    const auto buttons = bar->findChildren<QToolButton*>();
    for (QToolButton* b : buttons) {
        if (b->text() == text) {
            return b;
        }
    }
    return nullptr;
}

QPushButton* actionButton(FindBar* bar, const QString& text)
{
    const auto buttons = bar->findChildren<QPushButton*>();
    for (QPushButton* b : buttons) {
        if (b->text() == text) {
            return b;
        }
    }
    return nullptr;
}
}  // namespace

class TestFind : public QObject {
    Q_OBJECT
private slots:
    void findNavigation();
    void caseSensitive();
    void replaceOneAndAll();
};

void TestFind::findNavigation()
{
    CodeView view;
    view.resize(900, 600);
    view.show();
    EditorWidget* ed = view.editor();
    ed->setDocumentInfo(QStringLiteral("a.v"), DocKind::Plain);
    ed->setLoadedText(QStringLiteral("alpha beta alpha\ngamma alpha\n"),
                      false, TextEncoding::Utf8);
    QTest::keyClick(ed, Qt::Key_F, Qt::ControlModifier);
    QVERIFY(view.findBar()->isVisible());
    auto* field = view.findBar()->findChild<QLineEdit*>(
        QStringLiteral("findField"));
    QVERIFY(field != nullptr);
    QTest::keyClicks(field, QStringLiteral("alpha"));
    QTRY_COMPARE_WITH_TIMEOUT(view.searchHitCount(), 3, 3000);
    QCOMPARE(view.currentHitIndex(), 0);
    QCOMPARE(ed->textCursor().selectedText(), QStringLiteral("alpha"));
    QTest::keyClick(field, Qt::Key_Return);
    QTRY_COMPARE(view.currentHitIndex(), 1);
    QTest::keyClick(field, Qt::Key_Return);
    QTRY_COMPARE(view.currentHitIndex(), 2);
    QTest::keyClick(field, Qt::Key_Return);
    QTRY_COMPARE(view.currentHitIndex(), 0);
    QTest::keyClick(field, Qt::Key_Return, Qt::ShiftModifier);
    QTRY_COMPARE(view.currentHitIndex(), 2);
    QTest::keyClick(field, Qt::Key_Escape);
    QVERIFY(!view.findBar()->isVisible());
}

void TestFind::caseSensitive()
{
    CodeView view;
    view.resize(900, 600);
    view.show();
    EditorWidget* ed = view.editor();
    ed->setLoadedText(QStringLiteral("alpha ALPHA alpha\n"), false,
                      TextEncoding::Utf8);
    view.openFind(false);
    auto* field = view.findBar()->findChild<QLineEdit*>(
        QStringLiteral("findField"));
    QTest::keyClicks(field, QStringLiteral("alpha"));
    QTRY_COMPARE_WITH_TIMEOUT(view.searchHitCount(), 3, 3000);
    QToolButton* aa = buttonWithText(view.findBar(), QStringLiteral("Aa"));
    QVERIFY(aa != nullptr);
    aa->click();
    QTRY_COMPARE_WITH_TIMEOUT(view.searchHitCount(), 2, 3000);
    aa->click();
    QTRY_COMPARE_WITH_TIMEOUT(view.searchHitCount(), 3, 3000);
}

void TestFind::replaceOneAndAll()
{
    CodeView view;
    view.resize(900, 600);
    view.show();
    EditorWidget* ed = view.editor();
    ed->setLoadedText(QStringLiteral("foo foo foo\n"), false,
                      TextEncoding::Utf8);
    view.openFind(true);
    auto* field = view.findBar()->findChild<QLineEdit*>(
        QStringLiteral("findField"));
    auto* replField = view.findBar()->findChild<QLineEdit*>(
        QStringLiteral("replaceField"));
    QVERIFY(field != nullptr && replField != nullptr);
    QTest::keyClicks(field, QStringLiteral("foo"));
    QTRY_COMPARE_WITH_TIMEOUT(view.searchHitCount(), 3, 3000);
    QCOMPARE(view.currentHitIndex(), 0);
    QTest::keyClicks(replField, QStringLiteral("bar"));
    QPushButton* one = actionButton(view.findBar(), QStringLiteral("바꾸기"));
    QPushButton* all = actionButton(view.findBar(),
                                    QStringLiteral("모두 바꾸기"));
    QVERIFY(one != nullptr && all != nullptr);
    one->click();
    QCOMPARE(ed->toPlainText(), QStringLiteral("bar foo foo\n"));
    QTRY_COMPARE_WITH_TIMEOUT(view.searchHitCount(), 2, 3000);
    all->click();
    QCOMPARE(ed->toPlainText(), QStringLiteral("bar bar bar\n"));
    QVERIFY(ed->document()->isModified());
}

QTEST_MAIN(TestFind)
#include "test_find.moc"
