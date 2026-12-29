#include "ui/SettingsPopup.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

QString fieldLabel(sdim::MatchField field) {
  if (field == sdim::MatchField::Title) return QStringLiteral("제목");
  if (field == sdim::MatchField::Process) return QStringLiteral("프로세스");
  return QStringLiteral("전체");
}

}  // namespace

QWidget* SettingsPopup::buildRulesCard() {
  auto* card = new QFrame;
  card->setObjectName("sectionCard");
  auto* v = new QVBoxLayout(card);
  v->setContentsMargins(12, 10, 12, 12);
  v->setSpacing(8);
  auto* head = new QHBoxLayout;
  auto* lbl = new QLabel(QStringLiteral("대상 창"), card);
  lbl->setObjectName("sectionLabel");
  auto* hint = new QLabel(QStringLiteral("제목/프로세스명 부분일치"), card);
  hint->setObjectName("hintLabel");
  head->addWidget(lbl);
  head->addStretch(1);
  head->addWidget(hint);
  v->addLayout(head);
  auto* scroll = new QScrollArea(card);
  scroll->setWidgetResizable(true);
  scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  scroll->setFixedHeight(132);
  ruleHost_ = new QWidget(scroll);
  ruleLayout_ = new QVBoxLayout(ruleHost_);
  ruleLayout_->setContentsMargins(0, 0, 2, 0);
  ruleLayout_->setSpacing(5);
  scroll->setWidget(ruleHost_);
  v->addWidget(scroll);
  auto* row = new QHBoxLayout;
  row->setSpacing(6);
  ruleInput_ = new QLineEdit(card);
  ruleInput_->setObjectName("inputField");
  ruleInput_->setPlaceholderText(
      QStringLiteral("제목 또는 프로세스명 (예: chrome.exe)"));
  ruleInput_->setMaxLength(120);
  auto* add = new QPushButton(QStringLiteral("추가"), card);
  add->setObjectName("primaryBtn");
  add->setCursor(Qt::PointingHandCursor);
  connect(add, &QPushButton::clicked, this, [this]() {
    const QString text = ruleInput_->text().trimmed();
    if (text.isEmpty()) return;
    emit ruleSubmitted(text);
  });
  connect(ruleInput_, &QLineEdit::returnPressed, add, &QPushButton::click);
  row->addWidget(ruleInput_, 1);
  row->addWidget(add);
  v->addLayout(row);
  auto* browse = new QPushButton(QStringLiteral("열린 창에서 선택…"), card);
  browse->setObjectName("secondaryBtn");
  browse->setCursor(Qt::PointingHandCursor);
  connect(browse, &QPushButton::clicked, this, [this]() {
    showPickerPage();
    emit pickerRequested();
  });
  v->addWidget(browse);
  ruleMessage_ = new QLabel(card);
  ruleMessage_->setObjectName("ruleMessage");
  ruleMessage_->setWordWrap(true);
  ruleMessage_->hide();
  v->addWidget(ruleMessage_);
  refreshRuleRows();
  return card;
}

void SettingsPopup::refreshRuleRows() {
  while (QLayoutItem* item = ruleLayout_->takeAt(0)) {
    QWidget* w = item->widget();
    if (w != nullptr) {
      // The clicked row may be the sender of the current signal: defer.
      w->hide();
      w->deleteLater();
    }
    delete item;
  }
  if (state_.rules.isEmpty()) {
    auto* empty = new QLabel(
        QStringLiteral("아직 대상 창이 없습니다.\n아래에 추가하거나 열린 창에서 "
                       "선택하세요."),
        ruleHost_);
    empty->setObjectName("hintLabel");
    empty->setAlignment(Qt::AlignCenter);
    ruleLayout_->addWidget(empty);
  }
  for (int i = 0; i < state_.rules.size(); ++i) {
    const sdim::Rule rule = state_.rules.at(i);
    auto* row = new QFrame(ruleHost_);
    row->setObjectName("ruleRow");
    auto* h = new QHBoxLayout(row);
    h->setContentsMargins(8, 4, 4, 4);
    h->setSpacing(6);
    auto* field = new QLabel(fieldLabel(rule.field), row);
    field->setObjectName("ruleField");
    auto* text = new QLabel(rule.pattern, row);
    text->setObjectName("ruleText");
    text->setToolTip(rule.pattern);
    auto* del = new QToolButton(row);
    del->setObjectName("ruleRemove");
    del->setText(QStringLiteral("✕"));
    del->setCursor(Qt::PointingHandCursor);
    del->setToolTip(QStringLiteral("규칙 삭제"));
    connect(del, &QToolButton::clicked, this,
            [this, i]() { emit ruleRemoved(i); });
    h->addWidget(field);
    h->addWidget(text, 1);
    h->addWidget(del);
    ruleLayout_->addWidget(row);
  }
  ruleLayout_->addStretch(1);
}
