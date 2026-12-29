#include "ui/SettingsPopup.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSizePolicy>
#include <QStackedLayout>
#include <QStackedWidget>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include "ui/IconFactory.h"
#include "ui/RulePickerView.h"
#include "ui/Theme.h"

namespace {

// QStackedWidget reports the tallest page; report only the current page so
// the popup shrinks back when returning from the picker.
class PageStack : public QStackedWidget {
 public:
  using QStackedWidget::QStackedWidget;
  QSize sizeHint() const override {
    QWidget* page = currentWidget();
    return page != nullptr ? page->sizeHint() : QSize();
  }
  QSize minimumSizeHint() const override {
    QWidget* page = currentWidget();
    return page != nullptr ? page->minimumSizeHint() : QSize();
  }
};

}  // namespace

SettingsPopup::SettingsPopup(QWidget* parent) : QWidget(parent) {
  setObjectName("settingsPopup");
  setWindowTitle(QStringLiteral("Sol Dim"));
  setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
  setAttribute(Qt::WA_TranslucentBackground, true);
  setFixedWidth(400);
  setStyleSheet(theme::appStyle());
  buildUi();
}

void SettingsPopup::buildUi() {
  auto* outer = new QVBoxLayout(this);
  outer->setContentsMargins(0, 0, 0, 0);
  auto* root = new QWidget(this);
  root->setObjectName("popupRoot");
  outer->addWidget(root);
  auto* rootLay = new QVBoxLayout(root);
  rootLay->setContentsMargins(16, 14, 16, 12);
  rootLay->setSpacing(0);
  stack_ = new PageStack(root);
  stack_->setObjectName("popupStack");
  stack_->addWidget(buildSettingsPage());
  picker_ = new RulePickerView(root);
  picker_->setObjectName("pickerView");
  stack_->addWidget(picker_);
  if (auto* lay = qobject_cast<QStackedLayout*>(stack_->layout())) {
    lay->setStackingMode(QStackedLayout::StackOne);
  }
  rootLay->addWidget(stack_);
  connect(picker_, &RulePickerView::backRequested, this,
          [this]() { showSettingsPage(); });
  connect(picker_, &RulePickerView::addRequested, this,
          [this](const sdim::WindowCandidate& c) {
            emit pickerAddRequested(c);
          });
  connect(picker_, &RulePickerView::removeRequested, this,
          [this](const sdim::WindowCandidate& c) {
            emit pickerRemoveRequested(c);
          });
}

QWidget* SettingsPopup::buildSettingsPage() {
  auto* page = new QWidget;
  auto* v = new QVBoxLayout(page);
  v->setContentsMargins(0, 0, 0, 0);
  v->setSpacing(10);
  v->addWidget(buildHeader());
  v->addWidget(buildDarknessCard());
  v->addWidget(buildRulesCard());
  v->addWidget(buildHotkeysCard());
  v->addWidget(buildStartupCard());
  v->addWidget(buildFooter());
  return page;
}

QWidget* SettingsPopup::buildHeader() {
  auto* w = new QWidget;
  auto* h = new QHBoxLayout(w);
  h->setContentsMargins(2, 0, 0, 2);
  h->setSpacing(10);
  auto* logo = new QLabel(w);
  logo->setPixmap(iconfactory::logoPixmap(34));
  logo->setFixedSize(34, 34);
  auto* col = new QVBoxLayout;
  col->setSpacing(0);
  auto* title = new QLabel(QStringLiteral("Sol Dim"), w);
  title->setObjectName("popupTitle");
  auto* sub = new QLabel(QStringLiteral("창별 다크 오버레이 · v1.0"), w);
  sub->setObjectName("popupSub");
  col->addWidget(title);
  col->addWidget(sub);
  overlayBadge_ = new QLabel(QStringLiteral("● ON"), w);
  overlayBadge_->setObjectName("overlayBadge");
  overlayBadge_->setAlignment(Qt::AlignCenter);
  auto* close = new QToolButton(w);
  close->setObjectName("closeBtn");
  close->setText(QStringLiteral("✕"));
  close->setCursor(Qt::PointingHandCursor);
  close->setToolTip(QStringLiteral("숨기기 (설정은 트레이에 남습니다)"));
  connect(close, &QToolButton::clicked, this, &QWidget::hide);
  h->addWidget(logo);
  h->addLayout(col, 1);
  h->addWidget(overlayBadge_);
  h->addWidget(close);
  return w;
}

void SettingsPopup::switchPage(int index) {
  for (int i = 0; i < stack_->count(); ++i) {
    QWidget* page = stack_->widget(i);
    page->setSizePolicy(QSizePolicy::Preferred,
                        i == index ? QSizePolicy::Preferred
                                   : QSizePolicy::Ignored);
  }
  stack_->setCurrentIndex(index);
  stack_->updateGeometry();
  stack_->adjustSize();
  if (isVisible()) {
    adjustSize();
    QTimer::singleShot(0, this, [this]() { adjustSize(); });
  }
}

void SettingsPopup::showSettingsPage() { switchPage(0); }

void SettingsPopup::showPickerPage() { switchPage(1); }
