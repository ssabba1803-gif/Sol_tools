#pragma once

#include <QWidget>

#include "core/Types.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QSlider;
class QStackedWidget;
class QVBoxLayout;
class HotkeyEdit;
class RulePickerView;
class ToggleSwitch;

struct PopupState {
  int darkness = 35;
  sdim::ColorPreset preset = sdim::ColorPreset::Neutral;
  bool enabled = true;
  QList<sdim::Rule> rules;
  QString popupHotkey = QStringLiteral("F7");
  QString toggleHotkey = QStringLiteral("Ctrl+Alt+D");
  bool autostart = true;
};

// Frameless small dark settings popup (F7 / tray click). All edits are
// published as signals; the controller owns the real state and persistence.
class SettingsPopup : public QWidget {
  Q_OBJECT
 public:
  explicit SettingsPopup(QWidget* parent = nullptr);

  void setState(const PopupState& s);
  void setRules(const QList<sdim::Rule>& rules);
  void setCandidates(const QList<sdim::WindowCandidate>& list);
  void setHotkeyMessage(const QString& text, bool error);
  void setRuleMessage(const QString& text, bool error);
  void clearRuleInput();
  void showSettingsPage();
  void showPickerPage();
  void setOverlayBadge(bool enabled);

  int darkness() const;
  sdim::ColorPreset preset() const { return preset_; }
  QPushButton* presetButton(int index) const;
  RulePickerView* pickerView() const { return picker_; }

 signals:
  void darknessChanged(int percent);
  void presetChanged(sdim::ColorPreset preset);
  void enabledChanged(bool on);
  void ruleSubmitted(const QString& text);
  void ruleRemoved(int index);
  void popupHotkeyChanged(const QString& spec);
  void toggleHotkeyChanged(const QString& spec);
  void autostartChanged(bool on);
  void pickerRequested();
  void pickerAddRequested(const sdim::WindowCandidate& candidate);
  void pickerRemoveRequested(const sdim::WindowCandidate& candidate);
  void quitRequested();

 private:
  void buildUi();
  QWidget* buildSettingsPage();
  QWidget* buildHeader();
  QWidget* buildDarknessCard();
  QWidget* buildRulesCard();
  QWidget* buildHotkeysCard();
  QWidget* buildStartupCard();
  QWidget* buildFooter();
  void refreshRuleRows();
  void refreshPresetButtons();
  void switchPage(int index);
  void onPopupKeyCaptured(const QString& spec);
  void onToggleKeyCaptured(const QString& spec);

  QStackedWidget* stack_ = nullptr;
  RulePickerView* picker_ = nullptr;
  QSlider* slider_ = nullptr;
  QLabel* valueLabel_ = nullptr;
  QLabel* overlayBadge_ = nullptr;
  QLabel* footerHint_ = nullptr;
  QLabel* ruleMessage_ = nullptr;
  QLabel* hotkeyMessage_ = nullptr;
  QLineEdit* ruleInput_ = nullptr;
  QPushButton* presetBtns_[3] = {nullptr, nullptr, nullptr};
  QWidget* ruleHost_ = nullptr;
  QVBoxLayout* ruleLayout_ = nullptr;
  ToggleSwitch* enabledSwitch_ = nullptr;
  ToggleSwitch* autostartSwitch_ = nullptr;
  HotkeyEdit* popupKeyEdit_ = nullptr;
  HotkeyEdit* toggleKeyEdit_ = nullptr;
  PopupState state_;
  sdim::ColorPreset preset_ = sdim::ColorPreset::Neutral;
};
