#include "ui/AttachmentPanel.h"

#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>

#include "core/AttachmentKinds.h"
#include "core/AttachmentVisibility.h"
#include "core/TextUtil.h"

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
  m_bodyHtml = bodyHtml;
  for (const AttachmentRow& a : atts) {
    if (!attachvis::isVisibleRow(a, bodyHtml)) {
      continue;
    }
    m_items.append(a);
    const AttachKind kind = attachKind(a.name, a.mime);
    // Bidi controls are dropped from the shown name (spoofed extensions).
    const QString shown = textutil::stripBidiControls(a.name);
    auto* btn = new QPushButton(m_chipsHost);
    btn->setObjectName(QStringLiteral("attachChip"));
    btn->setCursor(Qt::PointingHandCursor);
    const QString tip = QStringLiteral("%1 (%2)").arg(
        shown, textutil::humanSize(a.sizeBytes));
    btn->setToolTip(tip);
    const QString text = chipPrefix(kind) +
                         textutil::excerpt(shown, 16) +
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
  m_saveBtn->setEnabled(!m_items.isEmpty());
}

QPushButton* AttachmentPanel::chipForName(const QString& name) const {
  for (int i = 0; i < m_items.size(); ++i) {
    if (m_items.at(i).name == name) {
      return m_chips.value(i);
    }
  }
  return nullptr;
}
