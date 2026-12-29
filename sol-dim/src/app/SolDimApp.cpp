#include "app/SolDimApp.h"

#include <QCoreApplication>
#include <QCursor>
#include <QGuiApplication>
#include <QScreen>
#include <QTimer>
#include <utility>

#include "ui/SettingsPopup.h"
#include "ui/TrayController.h"

SolDimApp::SolDimApp(QObject* parent, const QString& iniPath,
                     std::unique_ptr<sdim::WindowBackend> backend)
    : QObject(parent), store_(iniPath), backend_(std::move(backend)) {
  if (!backend_) backend_.reset(sdim::createPlatformBackend());
  cfg_ = store_.load();
}

SolDimApp::~SolDimApp() {
  saveNow();
  if (backend_) backend_->clearOverlays();
  delete popup_;
}

void SolDimApp::saveNow() {
  if (saveTimer_ == nullptr) return;
  saveTimer_->stop();
  store_.save(cfg_);
}
bool SolDimApp::start() {
  popup_ = new SettingsPopup;
  tray_ = new TrayController(this);
  timer_ = new QTimer(this);
  timer_->setInterval(30);
  saveTimer_ = new QTimer(this);
  saveTimer_->setSingleShot(true);
  saveTimer_->setInterval(350);
  connect(timer_, &QTimer::timeout, this, &SolDimApp::tick);
  connect(saveTimer_, &QTimer::timeout, this, [this]() { store_.save(cfg_); });
  backend_->setHotkeyHandler(
      [this](sdim::HotkeyAction a) { handleHotkey(a); });
  connect(popup_, &SettingsPopup::darknessChanged, this,
          &SolDimApp::onDarkness);
  connect(popup_, &SettingsPopup::presetChanged, this, &SolDimApp::onPreset);
  connect(popup_, &SettingsPopup::enabledChanged, this, &SolDimApp::onEnabled);
  connect(popup_, &SettingsPopup::ruleSubmitted, this,
          &SolDimApp::onRuleSubmitted);
  connect(popup_, &SettingsPopup::ruleRemoved, this, &SolDimApp::onRuleRemoved);
  connect(popup_, &SettingsPopup::popupHotkeyChanged, this,
          &SolDimApp::onPopupHotkey);
  connect(popup_, &SettingsPopup::toggleHotkeyChanged, this,
          &SolDimApp::onToggleHotkey);
  connect(popup_, &SettingsPopup::autostartChanged, this,
          &SolDimApp::onAutostart);
  connect(popup_, &SettingsPopup::pickerRequested, this,
          &SolDimApp::onPickerRequested);
  connect(popup_, &SettingsPopup::pickerAddRequested, this,
          &SolDimApp::onPickerAdd);
  connect(popup_, &SettingsPopup::pickerRemoveRequested, this,
          &SolDimApp::onPickerRemove);
  connect(popup_, &SettingsPopup::quitRequested, this, [this]() {
    saveNow();
    QCoreApplication::quit();
  });
  connect(tray_, &TrayController::popupRequested, this,
          &SolDimApp::togglePopup);
  connect(tray_, &TrayController::toggleOverlayRequested, this,
          &SolDimApp::toggleOverlay);
  connect(tray_, &TrayController::quitRequested, this, [this]() {
    saveNow();
    QCoreApplication::quit();
  });
  if (!backend_->setAutostart(cfg_.autostart)) {
    autostartError_ = QStringLiteral("시작 프로그램 등록에 실패했습니다.");
  }
  applyHotkeys(cfg_.popupHotkey, cfg_.toggleHotkey);
  syncPopup();
  timer_->start();
  tick();
  return true;
}

void SolDimApp::tick() {
  refreshTimer();
  const bool active = cfg_.enabled && !cfg_.rules.isEmpty();
  const sdim::Snapshot snap = active ? backend_->capture() : sdim::Snapshot();
  const QList<sdim::OverlaySpec> specs = tracker_.compute(snap, cfg_);
  if (tracker_.changed()) backend_->syncOverlays(specs);
}

void SolDimApp::scheduleSave() { saveTimer_->start(); }

PopupState SolDimApp::popupState() const {
  PopupState s;
  s.darkness = cfg_.darkness;
  s.preset = cfg_.preset;
  s.enabled = cfg_.enabled;
  s.rules = cfg_.rules;
  s.popupHotkey = cfg_.popupHotkey;
  s.toggleHotkey = cfg_.toggleHotkey;
  s.autostart = cfg_.autostart;
  return s;
}

void SolDimApp::syncPopup() {
  popup_->setState(popupState());
  const QString err = hotkeyError_.isEmpty() ? autostartError_ : hotkeyError_;
  if (!err.isEmpty()) popup_->setHotkeyMessage(err, true);
  tray_->setHotkeys(cfg_.popupHotkey, cfg_.toggleHotkey);
  tray_->setOverlayEnabled(cfg_.enabled);
}

void SolDimApp::togglePopup() {
  if (popup_->isVisible()) {
    popup_->hide();
    return;
  }
  showPopup();
}

void SolDimApp::showPopup() {
  syncPopup();
  popup_->showSettingsPage();
  popup_->adjustSize();
  const QSize sz = popup_->size();
  const QPoint cursor = QCursor::pos();
  QScreen* screen = QGuiApplication::screenAt(cursor);
  if (screen == nullptr) screen = QGuiApplication::primaryScreen();
  if (screen == nullptr) {
    popup_->show();
    return;
  }
  const QRect area = screen->availableGeometry();
  const int maxX = area.right() - sz.width();
  const int maxY = area.bottom() - sz.height();
  const int x = qBound(area.left(), cursor.x() - sz.width() + 24, maxX);
  const int y = qBound(area.top(), cursor.y() - sz.height() - 12, maxY);
  popup_->move(x, y);
  popup_->show();
  popup_->raise();
  popup_->activateWindow();
}

void SolDimApp::toggleOverlay() {
  cfg_.enabled = !cfg_.enabled;
  syncPopup();
  scheduleSave();
  tick();
}
