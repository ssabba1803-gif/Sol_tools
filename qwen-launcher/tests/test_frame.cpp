#include "Check.h"
#include "core/WindowFrameGeom.h"
#include "ui/TitleBar.h"
#include "ui/WindowFrameNative.h"
#include "ui/WorkDirLabel.h"

#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>

#include "ui/ChatView.h"

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  using winframe::Hit;
  using winframe::Rect;
  // Vertical taskbar left/right, horizontal top/bottom.
  winframe::MaxInfo m = winframe::maxInfoFor(Rect{ 0, 0, 1920, 1080 },
                                             Rect{ 60, 0, 1860, 1080 });
  CHECK(m.x == 60 && m.y == 0 && m.w == 1860 && m.h == 1080);
  m = winframe::maxInfoFor(Rect{ 0, 0, 1920, 1080 },
                           Rect{ 0, 0, 1860, 1080 });
  CHECK(m.x == 0 && m.w == 1860);
  m = winframe::maxInfoFor(Rect{ 0, 0, 1920, 1080 },
                           Rect{ 0, 48, 1920, 1032 });
  CHECK(m.y == 48 && m.h == 1032);
  // Negative multi-monitor origin.
  m = winframe::maxInfoFor(Rect{ -1920, -200, 1920, 1080 },
                           Rect{ -1860, -200, 1860, 1040 });
  CHECK(m.x == 60 && m.y == 0 && m.w == 1860 && m.h == 1040);
  // Maximize clamp to work area.
  Rect r = winframe::clampToWork(Rect{ -8, -8, 1936, 1096 },
                                 Rect{ 60, 0, 1860, 1040 });
  CHECK(r.x == 60 && r.y == 0 && r.w == 1860 && r.h == 1040);
  r = winframe::clampToWork(Rect{ -8, -8, 1936, 1096 },
                            Rect{ 0, 0, 1860, 1040 });
  CHECK(r.x == 0 && r.w == 1860);
  CHECK(winframe::resizeBorder(96) == 8);
  CHECK(winframe::resizeBorder(144) == 12);
  CHECK(winframe::resizeBorder(192) == 16);
  // 8-direction resize border.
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

  // Caption band vs interactive controls (real TitleBar).
  QWidget win;
  win.resize(1000, 600);
  auto* bar = new TitleBar(&win);
  bar->setGeometry(0, 0, 1000, 50);
  win.show();
  pump(60);
  const QStringList names = { QStringLiteral("TitleBar") };
  // Empty space in the middle of the header drags the window.
  CHECK(windowFrameAllowsCaption(&win, names, QPoint(500, 25)));
  // Window buttons and the folder pill stay clickable (HTCLIENT).
  WorkDirButton* workDirBtn = bar->workDirButton();
  CHECK(workDirBtn != nullptr);
  const QPoint wdPt = workDirBtn->mapTo(&win, workDirBtn->rect().center());
  CHECK(!windowFrameAllowsCaption(&win, names, wdPt));
  TitleBar* tb = bar;
  QList<QToolButton*> btns = tb->findChildren<QToolButton*>();
  CHECK(!btns.isEmpty());
  const QPoint btnPt = btns.last()->mapTo(&win, btns.last()->rect().center());
  CHECK(!windowFrameAllowsCaption(&win, names, btnPt));
  // Below the header is the chat client area.
  CHECK(!windowFrameAllowsCaption(&win, names, QPoint(500, 200)));

  // Work folder pill: elided-left path, full path in tooltip, change signal.
  const QString longPath =
      QStringLiteral("C:/projects/lgdisplay/very/deep/rtl/work/folder");
  bar->setWorkDir(longPath);
  CHECK(workDirBtn->toolTip().contains(longPath));
  CHECK(workDirBtn->workDir() == longPath);
  CHECK(workDirBtn->text().endsWith(QStringLiteral("folder")));
  bar->setWorkDir(QString());
  CHECK(workDirBtn->text().contains(QStringLiteral("작업 폴더 없음")));

  // User bubble receipts: no ✓ / ✓✓ marks, only queue/failure status.
  ChatView cv;
  const int idOk = cv.addUserMessage(QStringLiteral("hi"), {}, false);
  const int idQ = cv.addUserMessage(QStringLiteral("queued"), {}, true);
  const QList<QPushButton*> chips =
      cv.findChildren<QPushButton*>(QStringLiteral("deliveryStatus"));
  CHECK(chips.size() == 2);
  bool sawQueued = false;
  for (QPushButton* s : chips) {
    CHECK(!s->text().contains(QStringLiteral("✓")));
    const bool queued = s->text() == QStringLiteral("대기 중");
    sawQueued = sawQueued || queued;
    CHECK(queued || s->text().isEmpty());
  }
  CHECK(sawQueued);
  cv.clearQueuedChip(idQ);
  for (QPushButton* s : chips) {
    CHECK(s->text().isEmpty());
  }
  cv.setUserFailed(idOk);
  CHECK(chips.at(0)->text().contains(QStringLiteral("!")));
  CHECK(chips.at(0)->text().contains(QStringLiteral("다시 시도")));
  return finishTest("qwen_frame_tests");
}
