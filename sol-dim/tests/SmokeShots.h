#pragma once

#include <QApplication>
#include <QDir>
#include <QFrame>
#include <QLayout>
#include <QLineEdit>
#include <QPixmap>
#include <QPushButton>
#include <QSignalSpy>
#include <QSlider>
#include <iostream>

#include "ui/HotkeyEdit.h"
#include "ui/RulePickerView.h"
#include "ui/SettingsPopup.h"

inline int g_smokeFailures = 0;

#define SMOKE_CHECK(cond)                                                  \
  do {                                                                     \
    if (!(cond)) {                                                         \
      ++g_smokeFailures;                                                   \
      std::cerr << "SMOKE FAIL " << __FILE__ << ":" << __LINE__ << " "     \
                << #cond << "\n";                                          \
    }                                                                      \
  } while (0)

inline void smokePump() {
  QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
  QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
  QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
}

inline PopupState smokeDemoState() {
  PopupState st;
  st.darkness = 35;
  st.preset = sdim::ColorPreset::Neutral;
  st.enabled = true;
  st.rules = {
      sdim::Rule{QStringLiteral("Messenger.exe"), sdim::MatchField::Process},
      sdim::Rule{QStringLiteral("회사 웹"), sdim::MatchField::Title},
      sdim::Rule{QStringLiteral("hwp"), sdim::MatchField::Any}};
  st.popupHotkey = QStringLiteral("F7");
  st.toggleHotkey = QStringLiteral("Ctrl+Alt+D");
  st.autostart = true;
  return st;
}

inline QList<sdim::WindowCandidate> smokeDemoCandidates() {
  return {
      {QStringLiteral("사내 메신저(2) - 김대리"),
       QStringLiteral("Messenger.exe"), true},
      {QStringLiteral("LG 그룹웨어 - Chrome"), QStringLiteral("chrome.exe"),
       false},
      {QStringLiteral("2026년 결산 보고서 - 한글"), QStringLiteral("Hwp.exe"),
       true},
      {QStringLiteral("주간 업무 회의 - Edge"), QStringLiteral("msedge.exe"),
       false},
      {QStringLiteral("회사 웹 포털 - Chrome"), QStringLiteral("chrome.exe"),
       true},
      {QStringLiteral("엑셀 원가표 - Excel"), QStringLiteral("EXCEL.EXE"),
       false}};
}

inline void smokeSettingsShot(SettingsPopup& popup, const QString& outDir) {
  popup.setState(smokeDemoState());
  popup.showSettingsPage();
  popup.show();
  smokePump();
  popup.adjustSize();
  smokePump();
  SMOKE_CHECK(popup.width() == 400);
  SMOKE_CHECK(popup.darkness() == 35);
  QSlider* slider = popup.findChild<QSlider*>(QStringLiteral("darknessSlider"));
  SMOKE_CHECK(slider != nullptr);
  SMOKE_CHECK(slider != nullptr && slider->minimum() == 10 &&
              slider->maximum() == 70);
  QSignalSpy darkSpy(&popup, &SettingsPopup::darknessChanged);
  if (slider != nullptr) slider->setValue(50);
  SMOKE_CHECK(darkSpy.count() == 1);
  if (slider != nullptr) slider->setValue(35);
  QPushButton* amber = popup.presetButton(1);
  SMOKE_CHECK(amber != nullptr);
  QSignalSpy presetSpy(&popup, &SettingsPopup::presetChanged);
  if (amber != nullptr) amber->click();
  SMOKE_CHECK(presetSpy.count() == 1);
  if (amber != nullptr) popup.presetButton(0)->click();
  HotkeyEdit* popupKey = popup.findChild<HotkeyEdit*>
      (QStringLiteral("popupHotkeyEdit"));
  SMOKE_CHECK(popupKey != nullptr);
  QSignalSpy hkSpy(&popup, &SettingsPopup::popupHotkeyChanged);
  if (popupKey != nullptr) popupKey->captured(QStringLiteral("F9"));
  SMOKE_CHECK(hkSpy.count() == 1);
  if (popupKey != nullptr) popupKey->captured(QStringLiteral("Ctrl+Alt+D"));
  SMOKE_CHECK(hkSpy.count() == 1);
  QLineEdit* ruleEdit = popup.findChild<QLineEdit*>
      (QStringLiteral("inputField"));
  QPushButton* addBtn = popup.findChild<QPushButton*>
      (QStringLiteral("primaryBtn"));
  QSignalSpy ruleSpy(&popup, &SettingsPopup::ruleSubmitted);
  SMOKE_CHECK(ruleEdit != nullptr && addBtn != nullptr);
  if (ruleEdit != nullptr) ruleEdit->setText(QStringLiteral("notepad.exe"));
  if (addBtn != nullptr) addBtn->click();
  SMOKE_CHECK(ruleSpy.count() == 1);
  popup.setState(smokeDemoState());
  popup.clearRuleInput();
  popup.setRuleMessage(QString(), false);
  popup.setHotkeyMessage(QString(), false);
  popup.adjustSize();
  smokePump();
  const QPixmap shot = popup.grab();
  SMOKE_CHECK(shot.width() == 400 && shot.height() > 450);
  SMOKE_CHECK(shot.save(outDir + QStringLiteral("/01_settings_popup.png")));
}

inline void smokePickerShot(SettingsPopup& popup, const QString& outDir) {
  popup.setCandidates(smokeDemoCandidates());
  popup.showPickerPage();
  smokePump();
  popup.adjustSize();
  smokePump();
  QWidget* picker = popup.pickerView();
  SMOKE_CHECK(picker != nullptr);
  SMOKE_CHECK(picker != nullptr &&
              picker->findChildren<QFrame*>(QStringLiteral("candidateRow"))
                      .size() == 6);
  QSignalSpy addSpy(&popup, &SettingsPopup::pickerAddRequested);
  // Simulate the controller refreshing the list while the clicked row lives
  // inside the emitting button's call stack.
  QObject::connect(&popup, &SettingsPopup::pickerAddRequested, &popup,
                   [&popup](const sdim::WindowCandidate&) {
                     popup.setCandidates(smokeDemoCandidates());
                   });
  const QList<QPushButton*> addBtns =
      picker->findChildren<QPushButton*>(QStringLiteral("addBtn"));
  SMOKE_CHECK(addBtns.size() == 3);
  if (!addBtns.isEmpty()) addBtns.at(0)->click();
  SMOKE_CHECK(addSpy.count() == 1);
  smokePump();
  SMOKE_CHECK(picker->findChildren<QFrame*>(QStringLiteral("candidateRow"))
                  .size() == 6);
  const QPixmap shot = popup.grab();
  SMOKE_CHECK(shot.width() == 400 && shot.height() > 400);
  SMOKE_CHECK(shot.save(outDir + QStringLiteral("/02_rule_picker.png")));
  popup.hide();
}
