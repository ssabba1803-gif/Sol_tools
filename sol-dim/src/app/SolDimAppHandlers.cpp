#include "app/SolDimApp.h"

#include <QTimer>

#include "core/DimColor.h"
#include "core/HotkeySpec.h"
#include "core/PickerModel.h"
#include "core/RuleMatcher.h"
#include "ui/SettingsPopup.h"

void SolDimApp::handleHotkey(sdim::HotkeyAction action) {
  QTimer::singleShot(0, this, [this, action]() {
    if (action == sdim::HotkeyAction::TogglePopup) {
      togglePopup();
      return;
    }
    toggleOverlay();
  });
}

void SolDimApp::applyHotkeys(const QString& popup, const QString& toggle) {
  QString err;
  if (backend_->registerHotkeys(popup, toggle, &err)) {
    hotkeyError_.clear();
    cfg_.popupHotkey = popup;
    cfg_.toggleHotkey = toggle;
    syncPopup();
    scheduleSave();
    return;
  }
  // A failed registration must not overwrite the user's saved hotkeys.
  // Restore the previously registered pair at runtime and report the
  // failure only as runtime state.
  const bool restored = backend_->registerHotkeys(
      cfg_.popupHotkey, cfg_.toggleHotkey, nullptr);
  if (restored) {
    hotkeyError_ = err;
  } else {
    hotkeyError_ = err + QStringLiteral(
        " 저장된 단축키 복원에도 실패해 현재 단축키가 동작하지 않습니다.");
  }
  syncPopup();
  popup_->setHotkeyMessage(hotkeyError_, true);
}

void SolDimApp::refreshTimer() {
  const bool active = cfg_.enabled && !cfg_.rules.isEmpty();
  if (active == timer_->isActive()) return;
  if (active) timer_->start(); else timer_->stop();
}

void SolDimApp::onDarkness(int percent) {
  cfg_.darkness = sdim::clampDarkness(percent);
  scheduleSave();
  tick();
}

void SolDimApp::onPreset(sdim::ColorPreset preset) {
  cfg_.preset = preset;
  scheduleSave();
  tick();
}

void SolDimApp::onEnabled(bool on) {
  cfg_.enabled = on;
  scheduleSave();
  tick();
}

void SolDimApp::onRuleSubmitted(const QString& text) {
  const sdim::Rule r = sdim::parseRule(text);
  if (!sdim::ruleValid(r)) {
    popup_->setRuleMessage(
        QStringLiteral("사용할 수 없는 규칙입니다. 다시 입력하세요."), true);
    return;
  }
  if (sdim::containsRule(cfg_.rules, r)) {
    popup_->setRuleMessage(QStringLiteral("이미 등록된 규칙입니다."), true);
    return;
  }
  cfg_.rules.append(r);
  popup_->setRules(cfg_.rules);
  popup_->clearRuleInput();
  popup_->setRuleMessage(
      QStringLiteral("추가했습니다: %1").arg(r.pattern), false);
  scheduleSave();
  tick();
}

void SolDimApp::onRuleRemoved(int index) {
  if (index < 0 || index >= cfg_.rules.size()) return;
  cfg_.rules.removeAt(index);
  popup_->setRules(cfg_.rules);
  popup_->setRuleMessage(QString(), false);
  scheduleSave();
  tick();
}

void SolDimApp::onPopupHotkey(const QString& spec) {
  applyHotkeys(spec, cfg_.toggleHotkey);
}

void SolDimApp::onToggleHotkey(const QString& spec) {
  applyHotkeys(cfg_.popupHotkey, spec);
}

void SolDimApp::onAutostart(bool on) {
  if (!backend_->setAutostart(on)) {
    syncPopup();
    popup_->setHotkeyMessage(
        QStringLiteral("자동 실행 설정을 변경하지 못했습니다."), true);
    return;
  }
  cfg_.autostart = on;
  scheduleSave();
}

void SolDimApp::refreshCandidates() {
  const sdim::Snapshot snap = backend_->capture();
  popup_->setCandidates(sdim::buildCandidates(snap, cfg_));
}

void SolDimApp::onPickerRequested() { refreshCandidates(); }

void SolDimApp::onPickerAdd(const sdim::WindowCandidate& candidate) {
  const sdim::Rule r = sdim::candidateRule(candidate);
  if (sdim::ruleValid(r) && !sdim::containsRule(cfg_.rules, r)) {
    cfg_.rules.append(r);
  }
  popup_->setRules(cfg_.rules);
  refreshCandidates();
  scheduleSave();
  tick();
}

void SolDimApp::onPickerRemove(const sdim::WindowCandidate& candidate) {
  QList<sdim::Rule> kept;
  for (const sdim::Rule& r : cfg_.rules) {
    if (sdim::candidateMatchesRule(candidate, r)) continue;
    kept.append(r);
  }
  cfg_.rules = kept;
  popup_->setRules(cfg_.rules);
  refreshCandidates();
  scheduleSave();
  tick();
}
