#include "ui/SettingsPopup.h"

#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QStackedWidget>

#include "core/DimColor.h"
#include "core/HotkeySpec.h"
#include "ui/HotkeyEdit.h"
#include "ui/RulePickerView.h"
#include "ui/ToggleSwitch.h"

int SettingsPopup::darkness() const { return slider_->value(); }

QPushButton* SettingsPopup::presetButton(int index) const {
  if (index < 0 || index > 2) return nullptr;
  return presetBtns_[index];
}

void SettingsPopup::setState(const PopupState& s) {
  state_ = s;
  preset_ = s.preset;
  {
    const QSignalBlocker block(slider_);
    slider_->setValue(sdim::clampDarkness(s.darkness));
    valueLabel_->setText(QStringLiteral("%1%").arg(slider_->value()));
  }
  {
    const QSignalBlocker block(enabledSwitch_);
    enabledSwitch_->setChecked(s.enabled);
  }
  {
    const QSignalBlocker block(autostartSwitch_);
    autostartSwitch_->setChecked(s.autostart);
  }
  popupKeyEdit_->setSpec(s.popupHotkey);
  toggleKeyEdit_->setSpec(s.toggleHotkey);
  setOverlayBadge(s.enabled);
  footerHint_->setText(QStringLiteral("%1 설정 · %2 ON/OFF")
                           .arg(s.popupHotkey, s.toggleHotkey));
  refreshPresetButtons();
  refreshRuleRows();
}

void SettingsPopup::setRules(const QList<sdim::Rule>& rules) {
  state_.rules = rules;
  refreshRuleRows();
}

void SettingsPopup::setCandidates(
    const QList<sdim::WindowCandidate>& list) {
  picker_->setCandidates(list);
}

void SettingsPopup::setHotkeyMessage(const QString& text, bool error) {
  if (text.isEmpty()) {
    hotkeyMessage_->hide();
    return;
  }
  hotkeyMessage_->setText(text);
  hotkeyMessage_->setStyleSheet(error ? QStringLiteral("color:#F87171;")
                                      : QStringLiteral("color:#4ADE80;"));
  hotkeyMessage_->show();
}

void SettingsPopup::setRuleMessage(const QString& text, bool error) {
  if (text.isEmpty()) {
    ruleMessage_->hide();
    return;
  }
  ruleMessage_->setText(text);
  ruleMessage_->setStyleSheet(error ? QStringLiteral("color:#F87171;")
                                    : QStringLiteral("color:#4ADE80;"));
  ruleMessage_->show();
}

void SettingsPopup::clearRuleInput() { ruleInput_->clear(); }

void SettingsPopup::setOverlayBadge(bool enabled) {
  overlayBadge_->setText(enabled ? QStringLiteral("● ON")
                                 : QStringLiteral("○ OFF"));
  const QString common = QStringLiteral(
      "border-radius:9px; padding:2px 8px; font-size:10px; font-weight:700;");
  overlayBadge_->setStyleSheet(
      enabled ? QStringLiteral("background:#173322; color:#4ADE80;") + common
              : QStringLiteral("background:#2A2A38; color:#9A9AB0;") + common);
}

void SettingsPopup::refreshPresetButtons() {
  for (int i = 0; i < 3; ++i) {
    if (presetBtns_[i] == nullptr) continue;
    presetBtns_[i]->setChecked(i == int(preset_));
  }
}

void SettingsPopup::onPopupKeyCaptured(const QString& spec) {
  const sdim::HotkeySpec parsed = sdim::parseHotkey(spec);
  if (!parsed.valid) {
    popupKeyEdit_->setSpec(state_.popupHotkey);
    setHotkeyMessage(parsed.error, true);
    return;
  }
  if (sdim::hotkeysConflict(parsed.canonical, state_.toggleHotkey)) {
    popupKeyEdit_->setSpec(state_.popupHotkey);
    setHotkeyMessage(
        QStringLiteral("오버레이 ON/OFF 단축키와 겹칩니다. 다른 키를 고르세요."),
        true);
    return;
  }
  state_.popupHotkey = parsed.canonical;
  popupKeyEdit_->setSpec(parsed.canonical);
  setHotkeyMessage(
      QStringLiteral("설정 팝업 단축키를 %1로 변경했습니다.").arg(parsed.canonical),
      false);
  emit popupHotkeyChanged(parsed.canonical);
}

void SettingsPopup::onToggleKeyCaptured(const QString& spec) {
  const sdim::HotkeySpec parsed = sdim::parseHotkey(spec);
  if (!parsed.valid) {
    toggleKeyEdit_->setSpec(state_.toggleHotkey);
    setHotkeyMessage(parsed.error, true);
    return;
  }
  if (sdim::hotkeysConflict(parsed.canonical, state_.popupHotkey)) {
    toggleKeyEdit_->setSpec(state_.toggleHotkey);
    setHotkeyMessage(
        QStringLiteral("설정 팝업 단축키와 겹칩니다. 다른 키를 고르세요."),
        true);
    return;
  }
  state_.toggleHotkey = parsed.canonical;
  toggleKeyEdit_->setSpec(parsed.canonical);
  setHotkeyMessage(
      QStringLiteral("오버레이 단축키를 %1로 변경했습니다.").arg(parsed.canonical),
      false);
  emit toggleHotkeyChanged(parsed.canonical);
}
