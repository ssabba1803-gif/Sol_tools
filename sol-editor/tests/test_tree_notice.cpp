#include <QApplication>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeWidget>
#include "core/Theme.h"
#include "ui/FileTree.h"
namespace {
bool writeSmall(const QString& path, const QByteArray& data)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        return false;
    }
    return f.write(data) == data.size();
}
}  // namespace
class TestTreeNotice : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void treeTruncationAndError();
};
void TestTreeNotice::initTestCase()
{
    Theme::apply(*qApp);
}
void TestTreeNotice::treeTruncationAndError()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    for (int i = 0; i < 1503; ++i) {
        QVERIFY(writeSmall(dir.filePath(QStringLiteral("f%1.v").arg(i)),
                           QByteArray("x\n")));
    }
    FileTree tree;
    tree.resize(260, 500);
    tree.show();
    tree.setRootFolder(dir.path());
    QTRY_COMPARE_WITH_TIMEOUT(tree.topLevelItemCount(), 1501, 5000);
    QTreeWidgetItem* note = tree.topLevelItem(1500);
    QVERIFY(note->text(0).contains(QStringLiteral("1,500개 제한")));
    QVERIFY(note->text(0).contains(QStringLiteral("3개 더 있음")));
    QVERIFY(note->text(0).contains(QStringLiteral("전체 1503개")));
    QVERIFY(note->flags() == Qt::NoItemFlags);
    tree.setRootFolder(dir.filePath(QStringLiteral("missing")));
    QTRY_COMPARE_WITH_TIMEOUT(tree.topLevelItemCount(), 1, 3000);
    QVERIFY(tree.topLevelItem(0)->text(0).contains(
        QStringLiteral("폴더를 열 수 없습니다")));
}
QTEST_MAIN(TestTreeNotice)
#include "test_tree_notice.moc"
