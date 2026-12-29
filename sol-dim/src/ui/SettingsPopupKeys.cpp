#include "ui/SettingsPopup.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "ui/HotkeyEdit.h"
#include "ui/ToggleSwitch.h"

QWidget* SettingsPopup::buildHotkeysCard() {
  auto* card = new QFrame;
  card->setObjectName("sectionCard");
  auto* v = new QVBoxLayout(card);
  v->setContentsMargins(12, 10, 12, 12);
  v->setSpacing(8);
  auto* lbl = new QLabel(QStringLiteral("전역 단축키"), card);
  lbl->setObjectName("sectionLabel");
  v->addWidget(lbl);
  auto* grid = new QGridLayout;
  grid->setHorizontalSpacing(8);
  grid->setVerticalSpacing(6);
  auto* l1 = new QLabel(QStringLiteral("설정 팝업"), card);
  l1->setObjectName("fieldLabel");
  popupKeyEdit_ = new HotkeyEdit(card);
  popupKeyEdit_->setObjectName("popupHotkeyEdit");
  popupKeyEdit_->setSpec(QStringLiteral("F7"));
  auto* l2 = new QLabel(QStringLiteral("오버레이 ON/OFF"), card);
  l2->setObjectName("fieldLabel");
  toggleKeyEdit_ = new HotkeyEdit(card);
  toggleKeyEdit_->setObjectName("toggleHotkeyEdit");
  toggleKeyEdit_->setSpec(QStringLiteral("Ctrl+Alt+D"));
  grid->addWidget(l1, 0, 0);
  grid->addWidget(popupKeyEdit_, 0, 1);
  grid->addWidget(l2, 1, 0);
  grid->addWidget(toggleKeyEdit_, 1, 1);
  grid->setColumnStretch(1, 1);
  v->addLayout(grid);
  auto* hint = new QLabel(
      QStringLiteral("칸을 누른 뒤 새 키를 누르면 변경됩니다 (Esc 취소)"), card);
  hint->setObjectName("hintLabel");
  v->addWidget(hint);
  hotkeyMessage_ = new QLabel(card);
  hotkeyMessage_->setObjectName("hotkeyMessage");
  hotkeyMessage_->setWordWrap(true);
  hotkeyMessage_->hide();
  v->addWidget(hotkeyMessage_);
  connect(popupKeyEdit_, &HotkeyEdit::captured, this,
          &SettingsPopup::onPopupKeyCaptured);
  connect(toggleKeyEdit_, &HotkeyEdit::captured, this,
          &SettingsPopup::onToggleKeyCaptured);
  return card;
}

QWidget* SettingsPopup::buildStartupCard() {
  auto* card = new QFrame;
  card->setObjectName("sectionCard");
  auto* v = new QVBoxLayout(card);
  v->setContentsMargins(12, 10, 12, 12);
  v->setSpacing(8);
  auto* lbl = new QLabel(QStringLiteral("시작 및 상태"), card);
  lbl->setObjectName("sectionLabel");
  v->addWidget(lbl);
  auto* r1 = new QHBoxLayout;
  auto* t1 = new QLabel(QStringLiteral("오버레이 켜기"), card);
  t1->setObjectName("fieldLabel");
  enabledSwitch_ = new ToggleSwitch(card);
  enabledSwitch_->setObjectName("enabledSwitch");
  connect(enabledSwitch_, &ToggleSwitch::toggled, this, [this](bool on) {
    setOverlayBadge(on);
    state_.enabled = on;
    emit enabledChanged(on);
  });
  r1->addWidget(t1);
  r1->addStretch(1);
  r1->addWidget(enabledSwitch_);
  v->addLayout(r1);
  auto* r2 = new QHBoxLayout;
  auto* col = new QVBoxLayout;
  col->setSpacing(0);
  auto* t2 = new QLabel(QStringLiteral("Windows 시작 시 자동 실행"), card);
  t2->setObjectName("fieldLabel");
  auto* sub2 = new QLabel(QStringLiteral("시작 프로그램에 등록 (기본 ON)"),
                          card);
  sub2->setObjectName("hintLabel");
  col->addWidget(t2);
  col->addWidget(sub2);
  autostartSwitch_ = new ToggleSwitch(card);
  autostartSwitch_->setObjectName("autostartSwitch");
  connect(autostartSwitch_, &ToggleSwitch::toggled, this, [this](bool on) {
    state_.autostart = on;
    emit autostartChanged(on);
  });
  r2->addLayout(col, 1);
  r2->addWidget(autostartSwitch_);
  v->addLayout(r2);
  return card;
}

QWidget* SettingsPopup::buildFooter() {
  auto* w = new QWidget;
  auto* h = new QHBoxLayout(w);
  h->setContentsMargins(2, 2, 0, 0);
  footerHint_ = new QLabel(w);
  footerHint_->setObjectName("footerHint");
  footerHint_->setText(QStringLiteral("F7 설정 · Ctrl+Alt+D ON/OFF"));
  auto* quit = new QPushButton(QStringLiteral("종료"), w);
  quit->setObjectName("dangerBtn");
  quit->setCursor(Qt::PointingHandCursor);
  connect(quit, &QPushButton::clicked, this, &SettingsPopup::quitRequested);
  h->addWidget(footerHint_, 1);
  h->addWidget(quit);
  return w;
}
