#include "ui/ChatView.h"

#include <QHBoxLayout>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

#include "ui/AssistantBubble.h"
#include "ui/UserBubble.h"

ChatView::ChatView(QWidget* parent) : QScrollArea(parent) {
  setObjectName(QStringLiteral("chatArea"));
  setWidgetResizable(true);
  setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  setFrameShape(QFrame::NoFrame);
  m_canvas = new QWidget(this);
  m_canvas->setObjectName(QStringLiteral("chatCanvas"));
  m_layout = new QVBoxLayout(m_canvas);
  m_layout->setContentsMargins(0, 50, 0, 8);
  m_layout->setSpacing(0);
  m_layout->addStretch(1);
  setWidget(m_canvas);
}

void ChatView::insertWidget(QWidget* w) {
  m_layout->insertWidget(m_layout->count() - 1, w);
}

QWidget* ChatView::wrapRow(QWidget* child, int rightMargin) {
  auto* row = new QWidget(m_canvas);
  auto* lay = new QHBoxLayout(row);
  lay->setContentsMargins(14, 3, rightMargin, 3);
  lay->addWidget(child, 0, Qt::AlignLeft);
  lay->addStretch(1);
  return row;
}

void ChatView::applyStatusState(QPushButton* s, const char* state,
                                const QString& text) {
  s->setProperty("state", state);
  s->setText(text);
  s->style()->unpolish(s);
  s->style()->polish(s);
}

int ChatView::addUserMessage(const QString& text, const QStringList& chips,
                             bool queued) {
  const int id = m_nextId++;
  const UserBubbleParts parts =
      makeUserBubble(text, chips, queued, m_canvas);
  if (parts.status) {
    applyStatusState(parts.status, queued ? "wait" : "sent",
                     queued ? QStringLiteral("대기 중") : QString());
    parts.status->setVisible(queued);
    m_chips.insert(id, parts.status);
    connect(parts.status, &QPushButton::clicked, this,
            [this, id]() { emit retryRequested(id); });
  }
  insertWidget(parts.root);
  scrollToBottom();
  return id;
}

void ChatView::clearQueuedChip(int id) {
  QPushButton* s = m_chips.value(id);
  if (s) {
    applyStatusState(s, "sent", QString());
    s->setVisible(false);
  }
}

void ChatView::setUserFailed(int id) {
  QPushButton* s = m_chips.value(id);
  if (s) {
    applyStatusState(s, "fail",
                     QStringLiteral("!  전송 실패 · 다시 시도"));
    s->setVisible(true);
  }
}

int ChatView::addAssistantMessage() {
  const int id = m_nextId++;
  auto* b = new AssistantBubble(m_canvas);
  b->setZoomPx(m_fontPx);
  m_asst.insert(id, b);
  connect(b, &AssistantBubble::stopClicked, this,
          &ChatView::stopRequested);
  QWidget* row = wrapWide(b);
  m_lastAsst = b;
  m_lastAsstRow = row;
  insertWidget(row);
  scrollToBottom();
  return id;
}

void ChatView::appendAssistant(int id, const QString& delta) {
  AssistantBubble* b = m_asst.value(id);
  if (b) {
    b->appendText(delta);
  }
}

void ChatView::finishAssistant(int id, bool aborted, bool error) {
  AssistantBubble* b = m_asst.value(id);
  if (!b) {
    return;
  }
  b->finalize(aborted, error);
  scrollToBottom();
}

void ChatView::setAssistantError(int id, const QString& message) {
  AssistantBubble* b = m_asst.value(id);
  if (!b) {
    return;
  }
  b->setFullText(QStringLiteral("⚠ ") + message);
  b->finalize(false, true);
}

int ChatView::addAssistantFilled(const QString& text) {
  const int id = addAssistantMessage();
  AssistantBubble* b = m_asst.value(id);
  if (b) {
    b->setFullText(text);
    b->finalize(false, false);
  }
  return id;
}
