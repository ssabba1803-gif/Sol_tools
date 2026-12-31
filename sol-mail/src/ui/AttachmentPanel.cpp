#include "ui/AttachmentPanel.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

#include "core/AttachmentKinds.h"
#include "core/AttachmentVisibility.h"
#include "core/TextUtil.h"

AttachmentPanel::AttachmentPanel(QWidget* parent) : QWidget(parent) {
  setObjectName(QStringLiteral("attachPanel"));
  auto* outer = new QVBoxLayout(this);
  outer->setContentsMargins(16, 8, 16, 10);
  outer->setSpacing(6);
  // Header row: "첨부 N" on the left, "전체 저장" on the right.
  auto* head = new QHBoxLayout();
  head->setContentsMargins(0, 0, 0, 0);
  head->setSpacing(6);
  m_title = new QLabel(QStringLiteral("첨부 0"), this);
  m_title->setObjectName(QStringLiteral("attachTitle"));
  head->addWidget(m_title);
  head->addStretch(1);
  m_saveBtn = new QPushButton(QStringLiteral("전체 저장"), this);
  m_saveBtn->setObjectName(QStringLiteral("attachSaveBtn"));
  m_saveBtn->setCursor(Qt::PointingHandCursor);
  m_saveBtn->setToolTip(
      QStringLiteral("이 메일의 첨부파일을 모두 다운로드 폴더에 저장"));
  head->addWidget(m_saveBtn);
  outer->addLayout(head);
  m_chipsHost = new QWidget(this);
  m_chipsHost->setObjectName(QStringLiteral("attachChips"));
  m_chipLayout = new QHBoxLayout(m_chipsHost);
  m_chipLayout->setContentsMargins(0, 0, 0, 0);
  m_chipLayout->setSpacing(6);
  m_chipLayout->addStretch(1);
  outer->addWidget(m_chipsHost);
  // Completion notice: "N개 저장됨 · <폴더>" + 폴더 열기.
  auto* noticeRow = new QHBoxLayout();
  noticeRow->setContentsMargins(0, 0, 0, 0);
  noticeRow->setSpacing(6);
  m_notice = new QLabel(this);
  m_notice->setObjectName(QStringLiteral("attachNotice"));
  m_notice->setWordWrap(true);
  m_notice->hide();
  noticeRow->addWidget(m_notice, 1);
  m_openBtn = new QPushButton(QStringLiteral("폴더 열기"), this);
  m_openBtn->setObjectName(QStringLiteral("attachOpenBtn"));
  m_openBtn->setCursor(Qt::PointingHandCursor);
  m_openBtn->hide();
  noticeRow->addWidget(m_openBtn);
  outer->addLayout(noticeRow);
  m_viewer = new QPlainTextEdit(this);
  m_viewer->setObjectName(QStringLiteral("attachText"));
  m_viewer->setReadOnly(true);
  m_viewer->setFixedHeight(96);
  m_viewer->hide();
  outer->addWidget(m_viewer);
  m_image = new QLabel(this);
  m_image->setObjectName(QStringLiteral("attachImage"));
  m_image->setAlignment(Qt::AlignCenter);
  m_image->setFixedHeight(110);
  m_image->hide();
  outer->addWidget(m_image);
  connect(m_saveBtn, &QPushButton::clicked, this,
          &AttachmentPanel::onSaveAllClicked);
  connect(m_openBtn, &QPushButton::clicked, this,
          &AttachmentPanel::onOpenFolderClicked);
}

void AttachmentPanel::clearAttachments() {
  while (m_chipLayout->count() > 0) {
    QLayoutItem* it = m_chipLayout->takeAt(0);
    if (it->widget()) {
      it->widget()->deleteLater();
    }
    delete it;
  }
  m_chipLayout->addStretch(1);
  m_chips.clear();
  m_items.clear();
  m_bodyHtml.clear();
  m_title->setText(QStringLiteral("첨부 0"));
  m_saveBtn->setEnabled(false);
  m_notice->clear();
  m_notice->hide();
  m_openBtn->hide();
  m_viewer->clear();
  m_viewer->hide();
  m_image->clear();
  m_image->hide();
}
