#include <QTemporaryDir>
#include <QTest>

#include "core/ProjectIndex.h"

namespace {
bool writeText(const QString& path, const QString& text)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        return false;
    }
    return f.write(text.toUtf8()) == text.toUtf8().size();
}
}  // namespace

class TestV12Project : public QObject {
    Q_OBJECT
private slots:
    void projectScan();
    void projectScanEmptyAndCancel();
};

void TestV12Project::projectScan()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(writeText(dir.filePath(QStringLiteral("alpha.v")), QStringLiteral(
        "module alpha (input clk, output reg [7:0] q);\n"
        "  localparam W = 8;\n"
        "  reg internal_sig;\n"
        "endmodule\n")));
    QVERIFY(writeText(dir.filePath(QStringLiteral("beta.sv")), QStringLiteral(
        "module beta (input clk);\n"
        "  alpha u_a (.clk(clk));\n"
        "endmodule\n")));
    QVERIFY(writeText(dir.filePath(QStringLiteral("notes.txt")),
                      QStringLiteral("wire outside;\n")));
    const std::shared_ptr<ProjectIndex> idx =
        scanProject(dir.path(), CancelFlag());
    QVERIFY(idx != nullptr);
    QCOMPARE(idx->files, 2);
    QVERIFY(idx->defs.contains(QStringLiteral("alpha")));
    QVERIFY(idx->defs.contains(QStringLiteral("internal_sig")));
    QVERIFY(idx->defs.contains(QStringLiteral("beta")));
    QVERIFY(!idx->defs.contains(QStringLiteral("outside")));
    QVERIFY(idx->moduleTexts.contains(QStringLiteral("alpha")));
    QVERIFY(idx->moduleTexts.contains(QStringLiteral("beta")));
    const IndexedDef p = idx->defs.value(QStringLiteral("internal_sig"));
    QCOMPARE(p.line, 2);
    QVERIFY(p.path.endsWith(QStringLiteral("alpha.v")));
    QVERIFY(p.ok());
}

void TestV12Project::projectScanEmptyAndCancel()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const std::shared_ptr<ProjectIndex> empty =
        scanProject(dir.path(), CancelFlag());
    QVERIFY(empty != nullptr);
    QCOMPARE(empty->files, 0);
    QVERIFY(empty->defs.isEmpty());
    CancelFlag cancel = makeCancelFlag();
    cancel->store(true);
    QVERIFY(writeText(dir.filePath(QStringLiteral("a.v")),
                      QStringLiteral("module a; endmodule\n")));
    const std::shared_ptr<ProjectIndex> c =
        scanProject(dir.path(), cancel);
    QCOMPARE(c->files, 0);
}

QTEST_MAIN(TestV12Project)
#include "test_v12_project.moc"
