#pragma once

#include <QObject>
#include <memory>

#include "core/SettingsStore.h"
#include "core/Types.h"
#include "core/WindowTracker.h"
#include "platform/WindowBackend.h"

class QTimer;
class SettingsPopup;
class TrayController;
struct PopupState;

// Wires config, tracker, platform backend, tray and the settings popup.
class SolDimApp : public QObject {
  Q_OBJECT
 public:
  explicit SolDimApp(QObject* parent = nullptr,
                     const QString& iniPath = QString(),
                     std::unique_ptr<sdim::WindowBackend> backend = nullptr);
  ~SolDimApp() override;

  bool start();
  void showPopup();
  void togglePopup();
  void toggleOverlay();
  const sdim::DimConfig& config() const { return cfg_; }
  SettingsPopup* popup() const { return popup_; }
  TrayController* tray() const { return tray_; }

 private:
  void saveNow();
  void tick();
  void refreshTimer();
  void syncPopup();
  void scheduleSave();
  void applyHotkeys(const QString& popup, const QString& toggle);
  void refreshCandidates();
  void handleHotkey(sdim::HotkeyAction action);
  PopupState popupState() const;

  void onDarkness(int percent);
  void onPreset(sdim::ColorPreset preset);
  void onEnabled(bool on);
  void onRuleSubmitted(const QString& text);
  void onRuleRemoved(int index);
  void onPopupHotkey(const QString& spec);
  void onToggleHotkey(const QString& spec);
  void onAutostart(bool on);
  void onPickerRequested();
  void onPickerAdd(const sdim::WindowCandidate& candidate);
  void onPickerRemove(const sdim::WindowCandidate& candidate);

  sdim::SettingsStore store_;
  sdim::DimConfig cfg_;
  sdim::WindowTracker tracker_;
  std::unique_ptr<sdim::WindowBackend> backend_;
  SettingsPopup* popup_ = nullptr;
  TrayController* tray_ = nullptr;
  QTimer* timer_ = nullptr;
  QTimer* saveTimer_ = nullptr;
  QString hotkeyError_;
  QString autostartError_;
};
