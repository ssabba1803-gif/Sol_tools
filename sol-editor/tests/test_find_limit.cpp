#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTest>
#include "core/Shortcuts.h"
#include "core/Theme.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"
#include "editor/FindBar.h"
class TestFindLimit : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void findBarTruncation();
};
void TestFindLimit::initTestCase()
{
    Theme::apply(*qApp);
    resetActionKeys();
}
void TestFindLimit::findBarTruncation()
{
    CodeView view;
    view.resize(900, 600);
    view.show();
    EditorWidget* ed = view.editor();
    QString text;
    text.reserve(100005);
    for (int i = 0; i < 50001; ++i) {
        text += QStringLiteral("a ");
    }
    ed->setLoadedText(text, false, TextEncoding::Utf8);
    view.openFind(true);
    auto* field = view.findBar()->findChild<QLineEdit*>("findField");
    field->setText(QStringLiteral("a"));
    QTRY_COMPARE_WITH_TIMEOUT(view.searchHitCount(), 50000, 5000);
    auto findNotice = [&](const QString& needle) {
        for (QLabel* label : view.findBar()->findChildren<QLabel*>(
                 QStringLiteral("countLabel"))) {
            if (label->isVisible() && label->text().contains(needle)) {
                return true;
            }
        }
        return false;
    };
    QVERIFY(findNotice(QStringLiteral("50,000개 초과")));
    view.findBar()->findChild<QLineEdit*>("replaceField")
        ->setText(QStringLiteral("b"));
    QPushButton* all = nullptr;
    for (QPushButton* b : view.findBar()->findChildren<QPushButton*>()) {
        if (b->text() == QStringLiteral("모두 바꾸기")) {
            all = b;
        }
    }
    QVERIFY(all != nullptr);
    all->click();
    QCOMPARE(ed->toPlainText(), text);
    QVERIFY(findNotice(QStringLiteral("모두 바꾸지 않았어요")));
}
QTEST_MAIN(TestFindLimit)
#include "test_find_limit.moc"
