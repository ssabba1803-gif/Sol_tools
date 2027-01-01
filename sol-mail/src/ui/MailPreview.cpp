#include "ui/MailPreview.h"

#include <QDateTime>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

#include "core/ListGrouping.h"
#include "ui/AttachmentPanel.h"
#include "ui/MailTextBrowser.h"

namespace {

void repolish(QWidget* w) {
  if (!w || !w->style()) {
    return;
  }
  w->style()->unpolish(w);
  w->style()->polish(w);
}

}  // namespace

MailPreview::MailPreview(QWidget* parent) : QWidget(parent) {
  setObjectName(QStringLiteral("previewPane"));
  auto* main = new QVBoxLayout(this);
  main->setContentsMargins(0, 0, 0, 0);
  main->setSpacing(0);
  m_header = new QWidget(this);
  m_header->setObjectName(QStringLiteral("previewHeader"));
  auto* hv = new QVBoxLayout(m_header);
  hv->setContentsMargins(18, 12, 18, 10);
  hv->setSpacing(6);
  auto* row1 = new QHBoxLayout();
  row1->setSpacing(6);
  m_prio = new QLabel(m_header);
  m_prio->setObjectName(QStringLiteral("prioPill"));
  row1->addWidget(m_prio);
  m_tag = new QLabel(m_header);
  m_tag->setObjectName(QStringLiteral("tagChip"));
  row1->addWidget(m_tag);
  row1->addStretch(1);
  m_flagBtn = new QPushButton(m_header);
  m_flagBtn->setObjectName(QStringLiteral("ghostBtn"));
  m_flagBtn->setCheckable(true);
  m_flagBtn->setCursor(Qt::PointingHandCursor);
  m_flagBtn->setToolTip(QStringLiteral("후속 확인 고정 (Ctrl+G)"));
  row1->addWidget(m_flagBtn);
  m_modeBtn = new QPushButton(m_header);
  m_modeBtn->setObjectName(QStringLiteral("ghostBtn"));
  m_modeBtn->setCursor(Qt::PointingHandCursor);
  m_modeBtn->setToolTip(QStringLiteral("다크 테마 / 원본(흰색) 1클릭 전환"));
  row1->addWidget(m_modeBtn);
  hv->addLayout(row1);
  m_subject = new QLabel(m_header);
  m_subject->setObjectName(QStringLiteral("previewSubject"));
  m_subject->setWordWrap(true);
  m_subject->setTextInteractionFlags(Qt::TextSelectableByMouse);
  hv->addWidget(m_subject);
  m_meta = new QLabel(m_header);
  m_meta->setObjectName(QStringLiteral("previewMeta"));
  m_meta->setWordWrap(true);
  m_meta->setTextInteractionFlags(Qt::TextSelectableByMouse);
  hv->addWidget(m_meta);
  m_to = new QLabel(m_header);
  m_to->setObjectName(QStringLiteral("previewTo"));
  m_to->setWordWrap(true);
  hv->addWidget(m_to);
  auto* act = new QHBoxLayout();
  act->setSpacing(6);
  act->addStretch(1);
  m_imageBtn = new QPushButton(m_header);
  m_imageBtn->setObjectName(QStringLiteral("ghostBtn"));
  m_imageBtn->setCursor(Qt::PointingHandCursor);
  act->addWidget(m_imageBtn);
  hv->addLayout(act);
  m_summaryBox = new QFrame(m_header);
  m_summaryBox->setObjectName(QStringLiteral("summaryBox"));
  auto* sl = new QHBoxLayout(m_summaryBox);
  sl->setContentsMargins(10, 6, 10, 6);
  m_summary = new QLabel(m_summaryBox);
  m_summary->setObjectName(QStringLiteral("summaryText"));
  m_summary->setWordWrap(true);
  sl->addWidget(m_summary);
  hv->addWidget(m_summaryBox);
  main->addWidget(m_header);
  m_attach = new AttachmentPanel(this);
  main->addWidget(m_attach, 0);
  m_browser = new MailTextBrowser(this);
  main->addWidget(m_browser, 1);
  connect(m_modeBtn, &QPushButton::clicked, this,
          &MailPreview::onModeClicked);
  connect(m_flagBtn, &QPushButton::clicked, this,
          &MailPreview::onFlagClicked);
  connect(m_imageBtn, &QPushButton::clicked, this,
          &MailPreview::onImageClicked);
  connect(m_attach, &AttachmentPanel::savedAll, this,
          &MailPreview::attachmentsSaved);
  clearMail();
}

void MailPreview::clearMail() {
  m_detail = MailDetail();
  m_cidFiles.clear();
  m_remote.clear();
  m_allowExternal = false;
  m_blockedCount = 0;
  m_blockedUrls.clear();
  m_header->hide();
  m_attach->clearAttachments();
  m_attach->hide();
  m_browser->clearContent();
  m_browser->setProperty("light", !m_dark);
  repolish(m_browser);
  m_browser->setHtml(QStringLiteral(
      "<html><body style=\"color:#9C9CB0;\"><p align=\"center\" "
      "style=\"margin-top:140px; font-size:13px;\">메일을 선택하세요</p>"
      "</body></html>"));
}

void MailPreview::setDarkMode(bool dark) {
  if (m_dark == dark) {
    return;
  }
  m_dark = dark;
  updateModeUi();
  render();
  emit modeToggled(dark);
}

void MailPreview::updateModeUi() {
  m_modeBtn->setText(m_dark ? QStringLiteral("원본(흰색)")
                            : QStringLiteral("다크"));
  m_browser->setProperty("light", !m_dark);
  repolish(m_browser);
}

void MailPreview::onModeClicked() {
  setDarkMode(!m_dark);
}

void MailPreview::onImageClicked() {
  if (m_blockedUrls.isEmpty()) {
    return;
  }
  emit showImagesRequested(m_blockedUrls);
}
