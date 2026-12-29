#include "ui/RulePickerView.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

RulePickerView::RulePickerView(QWidget* parent) : QWidget(parent) {
  auto* root = new QVBoxLayout(this);
  root->setContentsMargins(0, 0, 0, 0);
  root->setSpacing(10);
  auto* head = new QHBoxLayout;
  head->setSpacing(8);
  auto* back = new QPushButton(QStringLiteral("← 설정"), this);
  back->setObjectName("secondaryBtn");
  back->setCursor(Qt::PointingHandCursor);
  connect(back, &QPushButton::clicked, this, &RulePickerView::backRequested);
  auto* title = new QLabel(QStringLiteral("대상 창 선택"), this);
  title->setObjectName("popupTitle");
  head->addWidget(back);
  head->addWidget(title, 1);
  root->addLayout(head);
  auto* sub = new QLabel(
      QStringLiteral("지금 열린 창입니다. 추가/제거를 누르면 바로 적용됩니다."),
      this);
  sub->setObjectName("popupSub");
  root->addWidget(sub);
  scroll_ = new QScrollArea(this);
  scroll_->setWidgetResizable(true);
  scroll_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  scroll_->setMinimumHeight(360);
  listHost_ = new QWidget(scroll_);
  listLayout_ = new QVBoxLayout(listHost_);
  listLayout_->setContentsMargins(0, 0, 2, 0);
  listLayout_->setSpacing(6);
  scroll_->setWidget(listHost_);
  root->addWidget(scroll_, 1);
  rebuild();
}

void RulePickerView::setCandidates(
    const QList<sdim::WindowCandidate>& list) {
  items_ = list;
  rebuild();
}

void RulePickerView::clearRows() {
  while (QLayoutItem* item = listLayout_->takeAt(0)) {
    QWidget* w = item->widget();
    if (w != nullptr) {
      // The clicked row may be the sender of the current signal: defer.
      w->hide();
      w->deleteLater();
    }
    delete item;
  }
}

QWidget* RulePickerView::makeRow(const sdim::WindowCandidate& cand) {
  auto* row = new QFrame(listHost_);
  row->setObjectName("candidateRow");
  auto* h = new QHBoxLayout(row);
  h->setContentsMargins(10, 7, 8, 7);
  h->setSpacing(8);
  auto* col = new QVBoxLayout;
  col->setSpacing(1);
  auto* title = new QLabel(cand.title, row);
  title->setObjectName("candidateTitle");
  title->setToolTip(cand.title);
  auto* meta = new QLabel(row);
  meta->setObjectName("candidateProc");
  const QString proc = cand.process.isEmpty() ? QStringLiteral("프로세스 정보 없음")
                                              : cand.process;
  meta->setText(cand.targeted ? proc + QStringLiteral("  ·  적용 중")
                              : proc);
  col->addWidget(title);
  col->addWidget(meta);
  auto* btn = new QPushButton(row);
  btn->setCursor(Qt::PointingHandCursor);
  if (cand.targeted) {
    btn->setObjectName("removeBtn");
    btn->setText(QStringLiteral("제거"));
    connect(btn, &QPushButton::clicked, this, [this, cand]() {
      emit removeRequested(cand);
    });
  } else {
    btn->setObjectName("addBtn");
    btn->setText(QStringLiteral("+ 추가"));
    connect(btn, &QPushButton::clicked, this, [this, cand]() {
      emit addRequested(cand);
    });
  }
  h->addLayout(col, 1);
  h->addWidget(btn);
  return row;
}

void RulePickerView::rebuild() {
  clearRows();
  if (items_.isEmpty()) {
    auto* empty = new QLabel(QStringLiteral("현재 감지된 창이 없습니다."),
                             listHost_);
    empty->setObjectName("hintLabel");
    empty->setAlignment(Qt::AlignCenter);
    listLayout_->addWidget(empty);
  }
  for (const sdim::WindowCandidate& c : items_) {
    listLayout_->addWidget(makeRow(c));
  }
  listLayout_->addStretch(1);
}
