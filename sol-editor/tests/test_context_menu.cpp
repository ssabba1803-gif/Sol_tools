#include <QTest>

#include "core/ContextMenuReg.h"
#include "core/ShellReveal.h"

class TestContextMenu : public QObject {
    Q_OBJECT
private slots:
    void commandLine();
    void entries();
    void platformState();
    void revealMissingPath();
};

void TestContextMenu::commandLine() {
    const QString exe =
        QStringLiteral("C:\\Program Files\\Sol Editor\\sol-editor.exe");
    const QString quoted =
        QStringLiteral("\"C:\\Program Files\\Sol Editor\\"
                       "sol-editor.exe\"");
    QCOMPARE(contextMenuCommandLine(exe, QStringLiteral("%1")),
             quoted + QStringLiteral(" \"%1\""));
    QCOMPARE(contextMenuCommandLine(exe, QStringLiteral("%V")),
             quoted + QStringLiteral(" \"%V\""));
}

void TestContextMenu::entries() {
    const QString exe = QStringLiteral("C:\\Tools\\sol-editor.exe");
    const QString icon = QStringLiteral("C:\\Tools\\icons\\sol_editor.ico");
    const QVector<ContextMenuCommand> cmds =
        contextMenuCommands(exe, icon);
    QCOMPARE(cmds.size(), 3);
    QCOMPARE(cmds.at(0).keyPath, QStringLiteral("*\\shell\\SolEditor"));
    QCOMPARE(cmds.at(1).keyPath,
             QStringLiteral("Directory\\shell\\SolEditor"));
    QCOMPARE(cmds.at(2).keyPath,
             QStringLiteral("Directory\\Background\\shell\\SolEditor"));
    for (const ContextMenuCommand& c : cmds) {
        QCOMPARE(c.label, QStringLiteral("Sol Editor로 열기"));
        QCOMPARE(c.icon, icon);
        QVERIFY(c.command.contains(QStringLiteral("\"C:\\Tools\\"
                                                  "sol-editor.exe\"")));
    }
    QVERIFY(cmds.at(0).command.endsWith(QStringLiteral("\"%1\"")));
    QVERIFY(cmds.at(1).command.endsWith(QStringLiteral("\"%1\"")));
    QVERIFY(cmds.at(2).command.endsWith(QStringLiteral("\"%V\"")));
}

void TestContextMenu::platformState() {
#ifdef Q_OS_WIN
    QVERIFY(true);
#else
    QVERIFY(!contextMenuRegistered());
    QString err;
    QVERIFY(!setContextMenuRegistered(true,
                                      QStringLiteral("/opt/sol-editor"),
                                      QString(), &err));
    QVERIFY(!err.isEmpty());
    QVERIFY(!setContextMenuRegistered(false,
                                      QStringLiteral("/opt/sol-editor"),
                                      QString(), &err));
#endif
}

void TestContextMenu::revealMissingPath() {
    QVERIFY(!revealInFileManager(QStringLiteral("/no/such/sol-path-xyz")));
}

QTEST_MAIN(TestContextMenu)
#include "test_context_menu.moc"
