#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "core/FileLoadService.h"
#include "core/Settings.h"
#include "core/ToolboxLink.h"

namespace {
bool writeRaw(const QString& path, const QByteArray& data)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        return false;
    }
    return f.write(data) == data.size();
}
}  // namespace

class TestToolbox : public QObject {
    Q_OBJECT
private slots:
    void cleanup();
    void binaryService();
    void toolboxMissing();
    void toolboxFakeLaunch();
};

void TestToolbox::cleanup()
{
    Settings::setToolboxPath(QString());
}

void TestToolbox::binaryService()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString ppt = dir.filePath(QStringLiteral("deck.pptx"));
    QVERIFY(writeRaw(ppt, QByteArray("PK\x03\x04\x00\x00clk", 9)));
    FileLoadService svc;
    QSignalSpy spy(&svc, &FileLoadService::loaded);
    svc.loadAsync(ppt);
    QVERIFY(spy.wait(3000));
    const auto r = spy.takeFirst().at(0).value<LoadedText>();
    QVERIFY(r.binary);
    QVERIFY(!r.ok);
    QVERIFY(r.text.isEmpty());
    QVERIFY(r.error.contains(QStringLiteral("바이너리")));
    const QString exact = dir.filePath(QStringLiteral("notes.txt"));
    QVERIFY(writeRaw(exact, QByteArray("hello\n")));
    svc.loadAsync(exact);
    QVERIFY(spy.wait(3000));
    const auto ok = spy.takeFirst().at(0).value<LoadedText>();
    QVERIFY(ok.ok);
    QCOMPARE(ok.text, QStringLiteral("hello\n"));
    QCOMPARE(ok.encoding, TextEncoding::Utf8);
}

void TestToolbox::toolboxMissing()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString vfile = dir.filePath(QStringLiteral("top.v"));
    QVERIFY(writeRaw(vfile, QByteArray("module top;\nendmodule\n")));
    Settings::setToolboxPath(QStringLiteral("/nonexistent/verilog_toolbox"));
    if (!resolveToolboxExecutable().isEmpty()) {
        QSKIP("verilog_toolbox is present on PATH");
    }
    QString error;
    QVERIFY(!launchToolbox(QStringLiteral("port_extractor"), vfile,
                           &error));
    QVERIFY(error.contains(QStringLiteral("찾을 수 없어요")));
    error.clear();
    QVERIFY(!launchToolbox(QStringLiteral("port_extractor"),
                           dir.filePath(QStringLiteral("x.txt")), &error));
    QVERIFY(error.contains(QStringLiteral("Verilog")));
    QCOMPARE(toolboxTools().size(), 3);
    QCOMPARE(QString::fromLatin1(toolboxTools().at(0).id),
             QStringLiteral("port_extractor"));
    QCOMPARE(QString::fromLatin1(toolboxTools().at(1).id),
             QStringLiteral("top_builder"));
    QCOMPARE(QString::fromLatin1(toolboxTools().at(2).id),
             QStringLiteral("apb_demux_gen"));
}

void TestToolbox::toolboxFakeLaunch()
{
#ifdef Q_OS_WIN
    QSKIP("shell script fixture is POSIX-only");
#else
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString out = dir.filePath(QStringLiteral("args.txt"));
    const QString script = dir.filePath(QStringLiteral("verilog_toolbox"));
    const QString content = QStringLiteral(
        "#!/bin/sh\nprintf '%s\\n' \"$@\" > \"%1\"\n").arg(out);
    QVERIFY(writeRaw(script, content.toUtf8()));
    QVERIFY(QFile::setPermissions(script, QFileDevice::ReadOwner
                                  | QFileDevice::WriteOwner
                                  | QFileDevice::ExeOwner));
    const QString vfile = dir.filePath(QStringLiteral("top.v"));
    QVERIFY(writeRaw(vfile, QByteArray("module top;\nendmodule\n")));
    Settings::setToolboxPath(script);
    QCOMPARE(resolveToolboxExecutable(), script);
    QString error;
    QVERIFY2(launchToolbox(QStringLiteral("port_extractor"), vfile,
                           &error), qPrintable(error));
    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(out), 3000);
    QFile f(out);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QStringList args = QString::fromUtf8(f.readAll())
                                 .split(QLatin1Char('\n'),
                                        Qt::SkipEmptyParts);
    QCOMPARE(args, QStringList({ QStringLiteral("--popup"),
                                 QStringLiteral("port_extractor"), vfile }));
#endif
}

QTEST_GUILESS_MAIN(TestToolbox)
#include "test_redteam_toolbox.moc"
