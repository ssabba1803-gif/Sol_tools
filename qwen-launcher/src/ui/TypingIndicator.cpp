#include "ui/TypingIndicator.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QTimer>

TypingIndicator::TypingIndicator(QWidget* parent) : QFrame(parent) {
  setObjectName(QStringLiteral("typingBubble"));
  setAttribute(Qt::WA_StyledBackground, true);
  setMaximumWidth(520);
  auto* lay = new QHBoxLayout(this);
  lay->setContentsMargins(14, 8, 16, 8);
  lay->setSpacing(0);
  m_label = new QLabel(this);
  m_label->setTextFormat(Qt::RichText);
  m_label->setStyleSheet(QStringLiteral("background:transparent;"));
  lay->addWidget(m_label);
  m_timer = new QTimer(this);
  m_timer->setInterval(340);
  connect(m_timer, &QTimer::timeout, this, &TypingIndicator::onTick);
  m_timer->start();
  paintLabel();
}

void TypingIndicator::setStatusText(const QString& text) {
  m_text = text;
  paintLabel();
}

void TypingIndicator::onTick() {
  m_phase = (m_phase + 1) % 4;
  paintLabel();
}

void TypingIndicator::paintLabel() {
  const QString dots = QStringLiteral("•").repeated(1 + m_phase);
  const QString pad = QStringLiteral("&nbsp;").repeated(3 - m_phase);
  const QString html =
      QStringLiteral("<span style=\"color:#A78BFA; font-size:14px; "
                     "letter-spacing:1px;\">%1%2</span>"
                     "&nbsp;&nbsp;<span style=\"color:#A5A5B8; "
                     "font-size:12px;\">%3</span>")
          .arg(dots, pad, m_text.toHtmlEscaped());
  m_label->setText(html);
}
