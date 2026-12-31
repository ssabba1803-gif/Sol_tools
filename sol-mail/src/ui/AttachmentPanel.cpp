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
  m_title = new QLabel(QStringLiteral("첨부 0"), this);
  m_title->setObjectName(QStringLiteral("attachTitle"));
  outer->addWidget(m_title);
  m_chipsHost = new QWidget(this);
  m_chipsHost->setObjectName(QStringLiteral("attachChips"));
  m_chipLayout = new QHBoxLayout(m_chipsHost);
  m_chipLayout->setContentsMargins(0, 0, 0, 0);
  m_chipLayout->setSpacing(6);
  m_chipLayout->addStretch(1);
  outer->addWidget(m_chipsHost);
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
  m_title->setText(QStringLiteral("첨부 0"));
  m_viewer->clear();
  m_viewer->hide();
  m_image->clear();
  m_image->hide();
}

void applyThumb(QPushButton* btn, const QString& abs) {
  const QPixmap pix(abs);
  if (pix.isNull()) {
    return;
  }
  btn->setIcon(
      QIcon(pix.scaled(46, 28, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
  btn->setIconSize(QSize(46, 28));
}

QString chipPrefix(AttachKind kind) {
  if (kind == AttachKind::Image) return QStringLiteral("🖼 ");
  if (kind == AttachKind::Text) return QStringLiteral("📝 ");
  if (kind == AttachKind::Document) return QStringLiteral("📄 ");
  return QStringLiteral("📎 ");
}

void AttachmentPanel::setAttachments(const QVector<AttachmentRow>& atts,
                                     const QString& root,
                                     const QString& bodyHtml) {
  clearAttachments();
  m_root = root;
  for (const AttachmentRow& a : atts) {
    if (!attachvis::isVisibleRow(a, bodyHtml)) {
      continue;
    }
    m_items.append(a);
    const AttachKind kind = attachKind(a.name, a.mime);
    auto* btn = new QPushButton(m_chipsHost);
    btn->setObjectName(QStringLiteral("attachChip"));
    btn->setCursor(Qt::PointingHandCursor);
    const QString tip = QStringLiteral("%1 (%2)").arg(
        a.name, textutil::humanSize(a.sizeBytes));
    btn->setToolTip(tip);
    const QString text = chipPrefix(kind) +
                         textutil::excerpt(a.name, 16) +
                         QStringLiteral("\n") +
                         textutil::humanSize(a.sizeBytes);
    btn->setText(text);
    const QString abs = QDir(root).filePath(a.relPath);
    if (kind == AttachKind::Image && !a.compressed && QFileInfo::exists(abs)) {
      applyThumb(btn, abs);
    }
    m_chipLayout->insertWidget(m_chipLayout->count() - 1, btn);
    m_chips.append(btn);
    connect(btn, &QPushButton::clicked, this, &AttachmentPanel::onChipClicked);
  }
  m_title->setText(QStringLiteral("첨부 %1").arg(m_items.size()));
}

QPushButton* AttachmentPanel::chipForName(const QString& name) const {
  for (int i = 0; i < m_items.size(); ++i) {
    if (m_items.at(i).name == name) {
      return m_chips.value(i);
    }
  }
  return nullptr;
}
