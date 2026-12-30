#include <QLabel>
#include <QTabBar>
#include <QTest>
#include <QToolButton>

#include "core/WindowFrameGeom.h"
#include "ui/WindowFrameNative.h"

class TestWindowFrame : public QObject {
    Q_OBJECT
private slots:
    void maximizeWorkArea();
    void clampMaximized();
    void dpiBorder();
    void hitTestEdgesAndCorners();
    void captionVsInteractive();
};

void TestWindowFrame::maximizeWorkArea() {
    using winframe::MaxInfo;
    using winframe::Rect;
    MaxInfo m = winframe::maxInfoFor(Rect{ 0, 0, 1920, 1080 },
                                     Rect{ 60, 0, 1860, 1080 });
    QCOMPARE(m.x, 60);
    QCOMPARE(m.y, 0);
    QCOMPARE(m.w, 1860);
    QCOMPARE(m.h, 1080);
    m = winframe::maxInfoFor(Rect{ 0, 0, 1920, 1080 },
                             Rect{ 0, 0, 1860, 1080 });
    QCOMPARE(m.x, 0);
    QCOMPARE(m.w, 1860);
    m = winframe::maxInfoFor(Rect{ 0, 0, 1920, 1080 },
                             Rect{ 0, 48, 1920, 1032 });
    QCOMPARE(m.y, 48);
    QCOMPARE(m.h, 1032);
    m = winframe::maxInfoFor(Rect{ 0, 0, 1920, 1080 },
                             Rect{ 0, 0, 1920, 1032 });
    QCOMPARE(m.y, 0);
    QCOMPARE(m.h, 1032);
    m = winframe::maxInfoFor(Rect{ -1920, -200, 1920, 1080 },
                             Rect{ -1860, -200, 1860, 1040 });
    QCOMPARE(m.x, 60);
    QCOMPARE(m.y, 0);
    QCOMPARE(m.w, 1860);
    QCOMPARE(m.h, 1040);
}

void TestWindowFrame::clampMaximized() {
    using winframe::Rect;
    // Overshooting maximize rect is clamped; left taskbar stays uncovered.
    const Rect work{ 60, 0, 1860, 1040 };
    Rect r = winframe::clampToWork(Rect{ -8, -8, 1936, 1096 }, work);
    QCOMPARE(r.x, 60);
    QCOMPARE(r.y, 0);
    QCOMPARE(r.w, 1860);
    QCOMPARE(r.h, 1040);
    const Rect workR{ 0, 0, 1860, 1040 };
    r = winframe::clampToWork(Rect{ -8, -8, 1936, 1096 }, workR);
    QCOMPARE(r.x, 0);
    QCOMPARE(r.w, 1860);
    const Rect workN{ -1860, -200, 1860, 1040 };
    r = winframe::clampToWork(Rect{ -1870, -210, 1900, 1090 }, workN);
    QCOMPARE(r.x, -1860);
    QCOMPARE(r.y, -200);
    QCOMPARE(r.w, 1860);
    QCOMPARE(r.h, 1040);
    r = winframe::clampToWork(Rect{ 100, 100, 800, 600 }, work);
    QCOMPARE(r.x, 100);
    QCOMPARE(r.w, 800);
}

void TestWindowFrame::dpiBorder() {
    QCOMPARE(winframe::resizeBorder(96), 8);
    QCOMPARE(winframe::resizeBorder(120), 10);
    QCOMPARE(winframe::resizeBorder(144), 12);
    QCOMPARE(winframe::resizeBorder(192), 16);
    QCOMPARE(winframe::resizeBorder(0), 8);
    QCOMPARE(winframe::resizeBorder(48), 4);
}

void TestWindowFrame::hitTestEdgesAndCorners() {
    using winframe::Hit;
    const int w = 1000;
    const int h = 700;
    const int b = 8;
    QCOMPARE(winframe::frameHitTest(4, 300, w, h, b, false), Hit::Left);
    QCOMPARE(winframe::frameHitTest(996, 300, w, h, b, false), Hit::Right);
    QCOMPARE(winframe::frameHitTest(500, 3, w, h, b, false), Hit::Top);
    QCOMPARE(winframe::frameHitTest(500, 696, w, h, b, false),
             Hit::Bottom);
    QCOMPARE(winframe::frameHitTest(2, 2, w, h, b, false), Hit::TopLeft);
    QCOMPARE(winframe::frameHitTest(998, 2, w, h, b, false),
             Hit::TopRight);
    QCOMPARE(winframe::frameHitTest(2, 698, w, h, b, false),
             Hit::BottomLeft);
    QCOMPARE(winframe::frameHitTest(998, 698, w, h, b, false),
             Hit::BottomRight);
    QCOMPARE(winframe::frameHitTest(500, 300, w, h, b, false),
             Hit::Client);
    QCOMPARE(winframe::frameHitTest(8, 300, w, h, b, false), Hit::Client);
    QCOMPARE(winframe::frameHitTest(12, 300, w, h, b * 2, false),
             Hit::Left);
    QCOMPARE(winframe::frameHitTest(2, 2, w, h, b, true), Hit::Client);
    QCOMPARE(winframe::frameHitTest(500, 3, w, h, b, true), Hit::Client);
}

void TestWindowFrame::captionVsInteractive() {
    QWidget win;
    win.resize(800, 600);
    auto* title = new QWidget(&win);
    title->setObjectName(QStringLiteral("titleBar"));
    title->setGeometry(8, 8, 700, 32);
    auto* tabs = new QTabBar(title);
    tabs->addTab(QStringLiteral("a.v"));
    tabs->setExpanding(false);
    tabs->setGeometry(0, 0, 300, 32);
    auto* path = new QLabel(QStringLiteral("C:/work/a.v"), title);
    path->setObjectName(QStringLiteral("pathLabel"));
    path->setGeometry(320, 0, 200, 32);
    auto* btn = new QToolButton(title);
    btn->setText(QStringLiteral("x"));
    btn->setGeometry(660, 4, 26, 24);
    win.show();
    QTest::qWait(30);
    const QStringList names = { QStringLiteral("titleBar") };
    QVERIFY(windowFrameAllowsCaption(&win, names, QPoint(400, 20)));
    QVERIFY(windowFrameAllowsCaption(&win, names, QPoint(560, 20)));
    QVERIFY(!windowFrameAllowsCaption(&win, names, QPoint(673, 16)));
    const QRect tabRect = tabs->tabRect(0);
    const QPoint tabPt =
        tabs->mapTo(&win, tabRect.center());
    QVERIFY(!windowFrameAllowsCaption(&win, names, tabPt));
    QVERIFY(windowFrameAllowsCaption(&win, names, QPoint(290, 16)));
    QVERIFY(!windowFrameAllowsCaption(&win, names, QPoint(400, 200)));
    QVERIFY(windowFrameIsInteractive(&win, QPoint(673, 16)));
    QVERIFY(!windowFrameIsInteractive(&win, QPoint(400, 20)));
}

QTEST_MAIN(TestWindowFrame)
#include "test_window_frame.moc"
