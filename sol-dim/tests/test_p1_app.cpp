#include <QApplication>
#include <QCoreApplication>
#include <QMetaObject>
#include <QTemporaryDir>
#include <QTest>

#include <memory>
#include <utility>

#include "AppFakes.h"
#include "Check.h"
#include "app/SolDimApp.h"
#include "core/RuleMatcher.h"
#include "core/WindowTracker.h"
#include "ui/SettingsPopup.h"
#include "ui/TrayController.h"

namespace {

sdim::WindowInfo win(quintptr id, const QString& title, sdim::Rect r) {
  sdim::WindowInfo w;
  w.id = id;
  w.visible = true;
  w.title = title;
  w.rect = r;
  return w;
}

// Tool/own windows are never targets, but they still clip overlays above a
// target window.
void testToolAndOwnOccludeWithoutTarget() {
  sdim::DimConfig cfg;
  cfg.rules.append(sdim::Rule{QStringLiteral("Doc"), sdim::MatchField::Title});
  cfg.rules.append(sdim::Rule{QStringLiteral("Sol Dim"),
                              sdim::MatchField::Title});
  sdim::Snapshot snap;
  snap.windows.append(win(1, QStringLiteral("Doc - Editor"),
                          sdim::Rect{0, 0, 800, 600}));
  sdim::WindowInfo tool = win(2, QStringLiteral("Doc menu"),
                              sdim::Rect{100, 100, 200, 100});
  tool.tool = true;
  snap.windows.prepend(tool);
  const QList<sdim::OverlaySpec> specs =
      sdim::WindowTracker::evaluate(snap, cfg);
  CHECK(specs.size() == 1);
  if (specs.size() == 1) {
    CHECK(specs.at(0).windowId == 1);
    CHECK((specs.at(0).visible !=
           QList<sdim::Rect>{sdim::Rect{0, 0, 800, 600}}));
  }
  sdim::Snapshot ownSnap;
  ownSnap.windows.append(win(3, QStringLiteral("Doc main"),
                             sdim::Rect{0, 0, 800, 600}));
  sdim::WindowInfo own = win(4, QStringLiteral("Sol Dim"),
                             sdim::Rect{0, 0, 400, 300});
  own.own = true;
  ownSnap.windows.prepend(own);
  const QList<sdim::OverlaySpec> ownSpecs =
      sdim::WindowTracker::evaluate(ownSnap, cfg);
  CHECK(ownSpecs.size() == 1);
  if (ownSpecs.size() == 1) CHECK(ownSpecs.at(0).windowId == 3);
  ownSnap.windows.removeFirst();
  ownSnap.windows.prepend(own);
  ownSnap.windows = {own};
  CHECK(sdim::WindowTracker::evaluate(ownSnap, cfg).isEmpty());
}

// Polling must be skipped while Sol Dim is disabled or has no rules, and
// overlays must be cleared once when dimming stops.
void testTickSkipsCaptureWhenInactive() {
  QTemporaryDir dir;
  CHECK(dir.isValid());
  auto fake = std::make_unique<FakeBackend>();
  FakeBackend* fb = fake.get();
  SolDimApp app(nullptr, dir.filePath(QStringLiteral("settings.ini")),
                std::move(fake));
  CHECK(app.start());
  CHECK(fb->captureCount == 0);
  sdim::WindowInfo w;
  w.id = 1;
  w.visible = true;
  w.title = QStringLiteral("Doc - Editor");
  w.rect = sdim::Rect{0, 0, 800, 600};
  fb->snapshot.windows.append(w);
  SettingsPopup* popup = app.popup();
  CHECK(popup != nullptr);
  if (popup == nullptr) return;
  QMetaObject::invokeMethod(popup, "ruleSubmitted",
                            Q_ARG(QString, QStringLiteral("title:Doc")));
  CHECK(app.config().rules.size() == 1);
  CHECK(fb->captureCount == 1);
  CHECK(fb->syncCount == 1);
  CHECK(fb->lastSynced.size() == 1);
  app.toggleOverlay();
  CHECK(!app.config().enabled);
  CHECK(fb->captureCount == 1);
  CHECK(fb->syncCount == 2);
  CHECK(fb->lastSynced.isEmpty());
  QTest::qWait(80);
  CHECK(fb->captureCount == 1);
  app.toggleOverlay();
  CHECK(app.config().enabled);
  CHECK(fb->captureCount == 2);
  CHECK(fb->syncCount == 3);
  CHECK(fb->lastSynced.size() == 1);
  // Removing the last rule also stops the polling loop.
  popup->setRules(app.config().rules);
  const int before = fb->captureCount;
  QMetaObject::invokeMethod(popup, "ruleRemoved", Q_ARG(int, 0));
  CHECK(app.config().rules.isEmpty());
  QTest::qWait(80);
  CHECK(fb->captureCount == before);
  CHECK(fb->lastSynced.isEmpty());
}

}  // namespace

int main(int argc, char** argv) {
  qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
  QApplication app(argc, argv);
  QApplication::setApplicationName(QStringLiteral("SolDimP1Tests"));
  testTickSkipsCaptureWhenInactive();
  testToolAndOwnOccludeWithoutTarget();
  return finishTest("sol_dim_p1_tests");
}
