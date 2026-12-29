#include <QApplication>
#include <QCoreApplication>
#include <QFile>
#include <QFocusEvent>
#include <QMetaObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>
#include <utility>

#include "AppFakes.h"
#include "Check.h"
#include "app/SolDimApp.h"
#include "core/HotkeySpec.h"
#include "core/SettingsStore.h"
#include "ui/HotkeyEdit.h"
#include "ui/SettingsPopup.h"
#include "ui/TrayController.h"

namespace {

QtMessageHandler g_prevHandler = nullptr;

// The offscreen QPA plugin has no system tray, so QSystemTrayIcon logs this
// harmless connection notice; everything else passes through.
void appMessageHandler(QtMsgType type, const QMessageLogContext& ctx,
                       const QString& msg) {
  if (msg.contains(QStringLiteral("systemTrayWindowChanged"))) return;
  if (g_prevHandler != nullptr) g_prevHandler(type, ctx, msg);
}

void beginCapture(HotkeyEdit& edit) {
  QFocusEvent in(QEvent::FocusIn);
  QCoreApplication::sendEvent(&edit, &in);
}

void testHotkeyEditCapture() {
  HotkeyEdit edit;
  beginCapture(edit);
  CHECK(edit.isCapturing());
  QSignalSpy spy(&edit, &HotkeyEdit::captured);
  QTest::keyClick(&edit, Qt::Key_A);
  CHECK(spy.count() == 0);
  CHECK(edit.isCapturing());
  CHECK(edit.text().contains(QStringLiteral("보조키")));
  QTest::keyClick(&edit, Qt::Key_5);
  CHECK(spy.count() == 0);
  QTest::keyClick(&edit, Qt::Key_A, Qt::ControlModifier);
  CHECK(spy.count() == 1);
  CHECK(spy.at(0).at(0).toString() == QStringLiteral("Ctrl+A"));
  CHECK(!edit.isCapturing());
  beginCapture(edit);
  QTest::keyClick(&edit, Qt::Key_F7);
  CHECK(spy.count() == 2);
  CHECK(spy.at(1).at(0).toString() == QStringLiteral("F7"));
  beginCapture(edit);
  QTest::keyClick(&edit, Qt::Key_5, Qt::AltModifier);
  CHECK(spy.count() == 3);
  CHECK(spy.at(2).at(0).toString() == QStringLiteral("Alt+5"));
}

void testDestructorSaves() {
  QTemporaryDir dir;
  CHECK(dir.isValid());
  const QString ini = dir.filePath(QStringLiteral("settings.ini"));
  {
    SolDimApp app(nullptr, ini);
    CHECK(app.start());
    CHECK(app.config().enabled);
    app.toggleOverlay();
    CHECK(!app.config().enabled);
  }
  sdim::SettingsStore store(ini);
  CHECK(QFile::exists(ini));
  CHECK(!store.load().enabled);
}

void testTrayQuitSaves() {
  QTemporaryDir dir;
  CHECK(dir.isValid());
  const QString ini = dir.filePath(QStringLiteral("settings.ini"));
  SolDimApp app(nullptr, ini);
  CHECK(app.start());
  app.toggleOverlay();
  CHECK(!app.config().enabled);
  TrayController* tray = app.tray();
  CHECK(tray != nullptr);
  if (tray != nullptr) {
    QMetaObject::invokeMethod(tray, "quitRequested");
  }
  sdim::SettingsStore store(ini);
  CHECK(QFile::exists(ini));
  CHECK(!store.load().enabled);
}

void testHotkeyApplyFailure() {
  QTemporaryDir dir;
  CHECK(dir.isValid());
  const QString ini = dir.filePath(QStringLiteral("settings.ini"));
  {
    auto fake = std::make_unique<FakeBackend>();
    FakeBackend* fb = fake.get();
    SolDimApp app(nullptr, ini, std::move(fake));
    CHECK(app.start());
    CHECK(fb->popupHotkey == QStringLiteral("F7"));
    SettingsPopup* popup = app.popup();
    CHECK(popup != nullptr);
    if (popup == nullptr) return;
    // Only the new combination fails: old hotkeys restored unchanged.
    fb->failSpec = QStringLiteral("Ctrl+Alt+X");
    QMetaObject::invokeMethod(popup, "popupHotkeyChanged",
                              Q_ARG(QString, QStringLiteral("Ctrl+Alt+X")));
    CHECK(app.config().popupHotkey == QStringLiteral("F7"));
    CHECK(fb->popupHotkey == QStringLiteral("F7"));
    CHECK(fb->toggleHotkey == QStringLiteral("Ctrl+Alt+D"));
    // Both new and restore fail: saved hotkeys survive; only runtime fails.
    fb->failAll = true;
    QMetaObject::invokeMethod(popup, "popupHotkeyChanged",
                              Q_ARG(QString, QStringLiteral("Ctrl+Alt+X")));
    CHECK(app.config().popupHotkey == QStringLiteral("F7"));
    CHECK(app.config().toggleHotkey == QStringLiteral("Ctrl+Alt+D"));
    HotkeyEdit* edit = popup->findChild<HotkeyEdit*>(
        QStringLiteral("popupHotkeyEdit"));
    CHECK(edit != nullptr);
    if (edit != nullptr) CHECK(edit->text() == QStringLiteral("F7"));
  }
  sdim::SettingsStore store(ini);
  CHECK(store.load().popupHotkey == QStringLiteral("F7"));
  CHECK(store.load().toggleHotkey == QStringLiteral("Ctrl+Alt+D"));
}

}  // namespace

int main(int argc, char** argv) {
  qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
  QApplication app(argc, argv);
  QApplication::setApplicationName(QStringLiteral("SolDimTests"));
  g_prevHandler = qInstallMessageHandler(appMessageHandler);
  testHotkeyEditCapture();
  testDestructorSaves();
  testTrayQuitSaves();
  testHotkeyApplyFailure();
  qInstallMessageHandler(g_prevHandler);
  return finishTest("sol_dim_app_tests");
}
