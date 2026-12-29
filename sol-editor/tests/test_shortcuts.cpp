#include <QPushButton>
#include <QSignalSpy>
#include <QTest>
#include <QTreeWidget>
#include "core/Settings.h"
#include "core/Shortcuts.h"
#include "editor/EditorWidget.h"
#include "ui/ShortcutsPanel.h"
class TestShortcuts : public QObject {
    Q_OBJECT
private slots:
    void init();
    void cleanup();
    void defaultsAndLookup();
    void assignConflictAndReset();
    void persistenceAndFallback();
    void editorRebind();
    void panelCaptureAndWarning();
    void panelReset();
};
void TestShortcuts::init()
{
    resetActionKeys();
}
void TestShortcuts::cleanup()
{
    resetActionKeys();
}
void TestShortcuts::defaultsAndLookup()
{
    QCOMPARE(actionKey(Action::Save), QKeySequence(QStringLiteral("Ctrl+S")));
    QCOMPARE(actionForSequence(QKeySequence(QStringLiteral("Ctrl+S"))),
             Action::Save);
    QCOMPARE(actionForSequence(QKeySequence(QStringLiteral("Ctrl+Shift+F"))),
             Action::FindInFiles);
    QCOMPARE(actionForSequence(QKeySequence(QStringLiteral("Ctrl+F"))),
             Action::Find);
    QCOMPARE(actionForSequence(QKeySequence(QStringLiteral("Alt+A"))),
             Action::RtlAlign);
    QCOMPARE(shortcutActions().size(), static_cast<int>(Action::Count));
    for (const ActionInfo& info : shortcutActions()) {
        QVERIFY(!actionLabel(info.action).isEmpty());
        QVERIFY(!actionKey(info.action).isEmpty());
    }
}
void TestShortcuts::assignConflictAndReset()
{
    Action conflict = Action::Count;
    QVERIFY(!assignActionKey(Action::Save,
                             QKeySequence(QStringLiteral("Ctrl+F")),
                             &conflict));
    QCOMPARE(conflict, Action::Find);
    QCOMPARE(actionKey(Action::Save),
             QKeySequence(QStringLiteral("Ctrl+S")));
    QVERIFY(!assignActionKey(Action::Save, QKeySequence(), &conflict));
    QVERIFY(assignActionKey(Action::Save,
                            QKeySequence(QStringLiteral("Ctrl+K")),
                            &conflict));
    QCOMPARE(actionKey(Action::Save),
             QKeySequence(QStringLiteral("Ctrl+K")));
    QCOMPARE(actionForSequence(QKeySequence(QStringLiteral("Ctrl+K"))),
             Action::Save);
    QCOMPARE(actionForSequence(QKeySequence(QStringLiteral("Ctrl+S"))),
             Action::Count);
    resetActionKeys();
    QCOMPARE(actionKey(Action::Save),
             QKeySequence(QStringLiteral("Ctrl+S")));
}
void TestShortcuts::persistenceAndFallback()
{
    QVERIFY(assignActionKey(Action::Save, QKeySequence("Ctrl+K")));
    reloadActionKeys();
    QCOMPARE(actionKey(Action::Save),
             QKeySequence(QStringLiteral("Ctrl+K")));
    QCOMPARE(Settings::shortcutValue(QStringLiteral("save")),
             QStringLiteral("Ctrl+K"));
    Settings::setShortcutValue(QStringLiteral("save"), QString());
    reloadActionKeys();
    QCOMPARE(actionKey(Action::Save),
             QKeySequence(QStringLiteral("Ctrl+S")));
    Settings::setShortcutValue(QStringLiteral("save"),
                               QStringLiteral("not-a-key"));
    reloadActionKeys();
    QCOMPARE(actionKey(Action::Save),
             QKeySequence(QStringLiteral("Ctrl+S")));
}
void TestShortcuts::editorRebind()
{
    QVERIFY(assignActionKey(Action::Save, QKeySequence("Ctrl+K")));
    EditorWidget ed;
    ed.resize(640, 420);
    ed.show();
    ed.setLoadedText(QStringLiteral("assign a = b;\n"), false,
                     TextEncoding::Utf8);
    QSignalSpy spy(&ed, &EditorWidget::saveRequested);
    QTest::keyClick(&ed, Qt::Key_S, Qt::ControlModifier);
    QCOMPARE(spy.count(), 0);
    QTest::keyClick(&ed, Qt::Key_K, Qt::ControlModifier);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(ed.toPlainText(), QStringLiteral("assign a = b;\n"));
}
void TestShortcuts::panelCaptureAndWarning()
{
    ShortcutsPanel panel;
    panel.resize(440, 520);
    panel.show();
    panel.open();
    QTreeWidget* list = panel.list();
    QCOMPARE(list->topLevelItemCount(), shortcutActions().size());
    const QRect r = list->visualItemRect(list->topLevelItem(0));
    QTest::mouseClick(list->viewport(), Qt::LeftButton, {}, r.center());
    QCOMPARE(panel.captureAction(), Action::Save);
    QTest::keyClick(&panel, Qt::Key_F, Qt::ControlModifier);
    QVERIFY(panel.warningText().contains(QStringLiteral("찾기")));
    QCOMPARE(actionKey(Action::Save),
             QKeySequence(QStringLiteral("Ctrl+S")));
    QCOMPARE(panel.captureAction(), Action::Count);
    QSignalSpy changed(&panel, &ShortcutsPanel::changed);
    panel.beginCapture(Action::Save);
    QTest::keyClick(&panel, Qt::Key_K, Qt::ControlModifier);
    QVERIFY(panel.warningText().isEmpty());
    QCOMPARE(actionKey(Action::Save),
             QKeySequence(QStringLiteral("Ctrl+K")));
    QCOMPARE(changed.count(), 1);
    QCOMPARE(list->topLevelItem(0)->text(1), QStringLiteral("Ctrl+K"));
}
void TestShortcuts::panelReset()
{
    QVERIFY(assignActionKey(Action::Save, QKeySequence("Ctrl+K")));
    ShortcutsPanel panel;
    panel.show();
    panel.open();
    const auto buttons = panel.findChildren<QPushButton*>();
    QPushButton* reset = nullptr;
    for (QPushButton* b : buttons) {
        if (b->text() == QStringLiteral("기본값 복원")) {
            reset = b;
        }
    }
    QVERIFY(reset != nullptr);
    reset->click();
    QCOMPARE(actionKey(Action::Save),
             QKeySequence(QStringLiteral("Ctrl+S")));
    QCOMPARE(Settings::shortcutValue(QStringLiteral("save")), QString());
    QCOMPARE(panel.list()->topLevelItem(0)->text(1),
             QStringLiteral("Ctrl+S"));
}
QTEST_MAIN(TestShortcuts)
#include "test_shortcuts.moc"
