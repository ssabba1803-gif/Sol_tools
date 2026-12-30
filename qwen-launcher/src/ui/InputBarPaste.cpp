#include "ui/InputBar.h"

#include <QApplication>
#include <QClipboard>
#include <QHBoxLayout>
#include <QLayoutItem>
#include <QMimeData>
#include <QPushButton>
#include <QToolButton>

// Ctrl+V: when the clipboard holds an image, take it as an attachment chip
// instead of pasting text. Text-only clipboards return false so the normal
// QPlainTextEdit paste runs unchanged.
bool InputBar::tryPasteImage() {
  const QClipboard* cb = QApplication::clipboard();
  const QMimeData* md = cb ? cb->mimeData() : nullptr;
  if (!md || !md->hasImage()) {
    return false;
  }
  const QImage img = cb->image();
  if (img.isNull()) {
    return false;
  }
  emit imagePasted(img);
  return true;
}

void InputBar::setAttachmentLabels(const QStringList& labels,
                                   const QList<QIcon>& icons) {
  while (QLayoutItem* item = m_chipLay->takeAt(0)) {
    QWidget* w = item->widget();
    if (w) {
      w->deleteLater();
    }
    delete item;
  }
  for (int i = 0; i < labels.size(); ++i) {
    auto* btn = new QPushButton(
        labels.at(i) + QStringLiteral("  ✕"), m_chipRow);
    btn->setObjectName(QStringLiteral("userAttach"));
    btn->setCursor(Qt::PointingHandCursor);
    btn->setFocusPolicy(Qt::NoFocus);
    if (i < icons.size() && !icons.at(i).isNull()) {
      btn->setIcon(icons.at(i));
      btn->setIconSize(QSize(24, 24));
    }
    connect(btn, &QPushButton::clicked, this,
            [this, i]() { emit attachmentRemoved(i); });
    m_chipLay->addWidget(btn);
  }
  m_chipLay->addStretch(1);
  m_hasAttach = !labels.isEmpty();
  m_chipRow->setVisible(m_hasAttach);
}
