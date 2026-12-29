#include "ui/SettingsPopup.h"

#include <QColor>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QVBoxLayout>

#include "core/DimColor.h"
#include "ui/IconFactory.h"

QWidget* SettingsPopup::buildDarknessCard() {
  auto* card = new QFrame;
  card->setObjectName("sectionCard");
  auto* v = new QVBoxLayout(card);
  v->setContentsMargins(12, 10, 12, 12);
  v->setSpacing(8);
  auto* head = new QHBoxLayout;
  auto* lbl = new QLabel(QStringLiteral("어둡기"), card);
  lbl->setObjectName("sectionLabel");
  valueLabel_ = new QLabel(QStringLiteral("35%"), card);
  valueLabel_->setObjectName("valueLabel");
  head->addWidget(lbl);
  head->addStretch(1);
  head->addWidget(valueLabel_);
  v->addLayout(head);
  slider_ = new QSlider(Qt::Horizontal, card);
  slider_->setObjectName("darknessSlider");
  slider_->setRange(sdim::kMinDarkness, sdim::kMaxDarkness);
  slider_->setSingleStep(1);
  slider_->setPageStep(5);
  slider_->setValue(sdim::kDefaultDarkness);
  connect(slider_, &QSlider::valueChanged, this, [this](int val) {
    valueLabel_->setText(QStringLiteral("%1%").arg(val));
    state_.darkness = val;
    emit darknessChanged(val);
  });
  v->addWidget(slider_);
  auto* range = new QHBoxLayout;
  auto* minL = new QLabel(QStringLiteral("10% · 덜 어둡게"), card);
  minL->setObjectName("hintLabel");
  auto* maxL = new QLabel(QStringLiteral("70% · 더 어둡게"), card);
  maxL->setObjectName("hintLabel");
  maxL->setAlignment(Qt::AlignRight);
  range->addWidget(minL);
  range->addStretch(1);
  range->addWidget(maxL);
  v->addLayout(range);
  auto* chips = new QHBoxLayout;
  chips->setSpacing(6);
  for (int i = 0; i < 3; ++i) {
    const auto preset = static_cast<sdim::ColorPreset>(i);
    auto* btn = new QPushButton(card);
    btn->setObjectName("presetChip");
    btn->setCheckable(true);
    btn->setCursor(Qt::PointingHandCursor);
    const sdim::Rgba base = sdim::presetBase(preset);
    btn->setIcon(QIcon(iconfactory::swatchPixmap(
        QColor(base.r * 2, base.g * 2, base.b * 2), 12)));
    btn->setIconSize(QSize(12, 12));
    btn->setText(sdim::presetLabel(preset));
    connect(btn, &QPushButton::clicked, this, [this, preset]() {
      preset_ = preset;
      refreshPresetButtons();
      state_.preset = preset;
      emit presetChanged(preset);
    });
    presetBtns_[i] = btn;
    chips->addWidget(btn, 1);
  }
  v->addLayout(chips);
  return card;
}
