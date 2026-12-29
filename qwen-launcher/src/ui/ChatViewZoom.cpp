#include "ui/ChatView.h"

#include <QHBoxLayout>
#include <QResizeEvent>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <QWidget>

#include "ui/AssistantBubble.h"

// Wide answer/card row: up to 92% of the chat viewport width.
QWidget* ChatView::wrapWide(QWidget* child) {
  auto* row = new QWidget(m_canvas);
  auto* lay = new QHBoxLayout(row);
  lay->setContentsMargins(14, 3, 4, 3);
  lay->setSpacing(0);
  child->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  lay->addWidget(child, 1);
  m_wide.append(child);
  updateWideWidths();
  return row;
}

void ChatView::updateWideWidths() {
  int w = int(viewport()->width() * 0.92);
  if (w < 240) {
    w = 240;
  }
  for (QWidget* child : m_wide) {
    if (child) {
      child->setMaximumWidth(w);
    }
  }
}

void ChatView::resizeEvent(QResizeEvent* e) {
  QScrollArea::resizeEvent(e);
  updateWideWidths();
}

void ChatView::setFontPx(int px) {
  const int v = qBound(9, px, 24);
  const bool changed = (v != m_fontPx);
  m_fontPx = v;
  m_canvas->setStyleSheet(
      QStringLiteral(
          "#assistantText{font-size:%1px;} #userBubble{font-size:%1px;} "
          "#noticeLabel{font-size:%2px;} #streamFooter{font-size:%2px;} "
          "#cardTitle{font-size:%2px;} "
          "QPlainTextEdit#logText{font-size:%2px;}")
          .arg(v)
          .arg(qMax(9, v - 2)));
  for (AssistantBubble* b : m_asst) {
    if (b) {
      b->setZoomPx(v);
    }
  }
  if (changed) {
    emit zoomChanged(v);
  }
}

void ChatView::wheelEvent(QWheelEvent* e) {
  if (e->modifiers() & Qt::ControlModifier) {
    const int step = e->angleDelta().y() > 0 ? 1 : -1;
    setFontPx(m_fontPx + step);
    e->accept();
    return;
  }
  QScrollArea::wheelEvent(e);
}
