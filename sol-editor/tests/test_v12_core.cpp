#include <QDir>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>
#include "core/NavHistory.h"
#include "core/QuickOpenIndex.h"
#include "core/SessionStore.h"
namespace {
NavLoc loc(const QString& path, int line)
{
    NavLoc l;
    l.path = path;
    l.line = line;
    l.col = 3;
    l.len = 2;
    return l;
}
}  // namespace
class TestV12Core : public QObject {
    Q_OBJECT
private slots:
    void sessionJsonRoundTrip();
    void sessionGarbageAndClamp();
    void sessionQSettingsRoundTrip();
    void navHistory();
};
void TestV12Core::sessionJsonRoundTrip()
{
    SessionState s;
    s.folder = QStringLiteral("/work/rtl");
    s.activeTab = 1;
    SessionTab t1;
    t1.path = QStringLiteral("/work/rtl/top.v");
    t1.cursorLine = 12;
    t1.cursorCol = 4;
    t1.scroll = 7;
    t1.bookmarks = { 2, 9, 40 };
    SessionTab t2;
    t2.path = QStringLiteral("/work/rtl/한글.sv");
    s.tabs = { t1, t2 };
    const QByteArray json = SessionStore::toJson(s);
    const SessionState back = SessionStore::fromJson(json);
    QCOMPARE(back.folder, s.folder);
    QCOMPARE(back.activeTab, 1);
    QCOMPARE(back.tabs.size(), 2);
    QCOMPARE(back.tabs.at(0).path, t1.path);
    QCOMPARE(back.tabs.at(0).cursorLine, 12);
    QCOMPARE(back.tabs.at(0).cursorCol, 4);
    QCOMPARE(back.tabs.at(0).scroll, 7);
    QCOMPARE(back.tabs.at(0).bookmarks, t1.bookmarks);
    QCOMPARE(back.tabs.at(1).path, t2.path);
    QVERIFY(SessionStore::toJson(SessionState()).size() > 2);
}
void TestV12Core::sessionGarbageAndClamp()
{
    QVERIFY(SessionStore::fromJson(QByteArray("not json")).isEmpty());
    QVERIFY(SessionStore::fromJson(QByteArray("[1,2,3]")).isEmpty());
    QVERIFY(SessionStore::fromJson(QByteArray()).isEmpty());
    const QByteArray evil = QByteArray(
        "{\"activeTab\":999,\"folder\":5,\"tabs\":["
        "{\"path\":\"\",\"line\":-5},"
        "{\"path\":\"a.v\",\"line\":-5,\"col\":\"x\",\"scroll\":1e12,"
        "\"bookmarks\":[-1,3,\"z\"]},7]}");
    const SessionState s = SessionStore::fromJson(evil);
    QCOMPARE(s.tabs.size(), 1);
    QCOMPARE(s.tabs.at(0).cursorLine, 0);
    QCOMPARE(s.tabs.at(0).cursorCol, 0);
    QCOMPARE(s.tabs.at(0).scroll, 0);
    QCOMPARE(s.tabs.at(0).bookmarks, QVector<int>{ 3 });
    QCOMPARE(s.activeTab, 0);
    QVERIFY(s.folder.isEmpty());
}
void TestV12Core::sessionQSettingsRoundTrip()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString ini = dir.filePath(QStringLiteral("s.ini"));
    SessionState s;
    SessionTab t;
    t.path = QStringLiteral("/x/a.v");
    t.bookmarks = { 1 };
    s.tabs = { t };
    s.activeTab = 0;
    {
        QSettings settings(ini, QSettings::IniFormat);
        SessionStore::save(settings, s);
    }
    {
        QSettings settings(ini, QSettings::IniFormat);
        const SessionState back = SessionStore::load(settings);
        QCOMPARE(back.tabs.size(), 1);
        QCOMPARE(back.tabs.at(0).path, t.path);
        SessionStore::clear(settings);
        QVERIFY(SessionStore::load(settings).isEmpty());
    }
}
void TestV12Core::navHistory()
{
    NavHistory h;
    QVERIFY(!h.canBack());
    QVERIFY(!h.canForward());
    const NavLoc a = loc(QStringLiteral("a.v"), 1);
    const NavLoc b = loc(QStringLiteral("b.v"), 2);
    const NavLoc c = loc(QStringLiteral("c.v"), 3);
    h.push(b);
    h.push(c);
    QVERIFY(!h.canForward());
    QVERIFY(h.canBack());
    QCOMPARE(h.backCount(), 2);
    NavLoc got = h.back(a);
    QCOMPARE(got.path, c.path);
    QVERIFY(h.canForward());
    got = h.back(got);
    QCOMPARE(got.path, b.path);
    QVERIFY(!h.canBack());
    QCOMPARE(h.backCount(), 0);
    NavLoc fwd = h.forward(got);
    QCOMPARE(fwd.path, c.path);
    fwd = h.forward(fwd);
    QCOMPARE(fwd.path, a.path);
    QVERIFY(!h.canForward());
    QCOMPARE(h.backCount(), 2);
    h.push(b);
    QVERIFY(!h.canForward());
    for (int i = 0; i < 260; ++i) {
        h.push(loc(QStringLiteral("p%1.v").arg(i), i));
    }
    QCOMPARE(h.backCount(), 200);
    h.clear();
    QVERIFY(!h.canBack());
}
QTEST_MAIN(TestV12Core)
#include "test_v12_core.moc"
