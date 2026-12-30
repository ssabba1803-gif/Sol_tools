#include <QApplication>
#include <QLineEdit>
#include <QToolButton>

#include "Check.h"
#include "core/WindowFrameGeom.h"
#include "ui/WindowFrameNative.h"

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  using winframe::Hit;
  using winframe::Rect;
  // Work-area maximize bounds: vertical taskbar left/right, horizontal
  // taskbar top/bottom, and a negative-origin secondary monitor.
  winframe::MaxInfo m = winframe::maxInfoFor(Rect{ 0, 0, 1920, 1080 },
                                             Rect{ 60, 0, 1860, 1080 });
  CHECK(m.x == 60 && m.y == 0 && m.w == 1860 && m.h == 1080);
  m = winframe::maxInfoFor(Rect{ 0, 0, 1920, 1080 },
                           Rect{ 0, 0, 1860, 1080 });
  CHECK(m.x == 0 && m.w == 1860);
  m = winframe::maxInfoFor(Rect{ 0, 0, 1920, 1080 },
                           Rect{ 0, 48, 1920, 1032 });
  CHECK(m.y == 48 && m.h == 1032);
  m = winframe::maxInfoFor(Rect{ 0, 0, 1920, 1080 },
                           Rect{ 0, 0, 1920, 1032 });
  CHECK(m.h == 1032);
  m = winframe::maxInfoFor(Rect{ -1920, -200, 1920, 1080 },
                           Rect{ -1860, -200, 1860, 1040 });
  CHECK(m.x == 60 && m.y == 0 && m.w == 1860 && m.h == 1040);
  Rect r = winframe::clampToWork(Rect{ -8, -8, 1936, 1096 },
                                 Rect{ 60, 0, 1860, 1040 });
  CHECK(r.x == 60 && r.y == 0 && r.w == 1860 && r.h == 1040);
  CHECK(winframe::resizeBorder(96) == 8);
  CHECK(winframe::resizeBorder(144) == 12);
  CHECK(winframe::resizeBorder(192) == 16);
  const int b = 8;
  CHECK(winframe::frameHitTest(3, 300, 1000, 700, b, false) == Hit::Left);
  CHECK(winframe::frameHitTest(997, 300, 1000, 700, b, false) ==
        Hit::Right);
  CHECK(winframe::frameHitTest(500, 2, 1000, 700, b, false) == Hit::Top);
  CHECK(winframe::frameHitTest(500, 698, 1000, 700, b, false) ==
        Hit::Bottom);
  CHECK(winframe::frameHitTest(2, 2, 1000, 700, b, false) == Hit::TopLeft);
  CHECK(winframe::frameHitTest(998, 2, 1000, 700, b, false) ==
        Hit::TopRight);
  CHECK(winframe::frameHitTest(2, 698, 1000, 700, b, false) ==
        Hit::BottomLeft);
  CHECK(winframe::frameHitTest(998, 698, 1000, 700, b, false) ==
        Hit::BottomRight);
  CHECK(winframe::frameHitTest(500, 300, 1000, 700, b, false) ==
        Hit::Client);
  CHECK(winframe::frameHitTest(2, 2, 1000, 700, b, true) == Hit::Client);
  // Interactive controls win over border/caption in every state.
  CHECK(winframe::resolveFrameHit(true, true, 999, 1, 1000, 700, b, true)
        == Hit::Client);
  CHECK(winframe::resolveFrameHit(false, false, 996, 300, 1000, 700, b,
                                  false) == Hit::Right);
  CHECK(winframe::resolveFrameHit(false, true, 500, 20, 1000, 700, b, true)
        == Hit::Caption);

  // topBar-like header: empty space is caption, controls stay HTCLIENT.
  QWidget win;
  win.resize(1200, 700);
  auto* bar = new QWidget(&win);
  bar->setObjectName(QStringLiteral("topBar"));
  bar->setGeometry(0, 0, 1200, 46);
  auto* search = new QLineEdit(bar);
  search->setGeometry(300, 8, 400, 30);
  auto* btn = new QToolButton(bar);
  btn->setGeometry(1150, 8, 28, 28);
  win.show();
  pump(60);
  const QStringList names = { QStringLiteral("topBar") };
  CHECK(windowFrameAllowsCaption(&win, names, QPoint(100, 20)));
  CHECK(!windowFrameAllowsCaption(&win, names, QPoint(400, 20)));
  CHECK(!windowFrameAllowsCaption(&win, names, QPoint(1164, 22)));
  CHECK(!windowFrameAllowsCaption(&win, names, QPoint(600, 200)));
  return finishTest("sol_frame_tests");
}
