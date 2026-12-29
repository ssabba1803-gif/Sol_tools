#include "ui/ChatView.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QScrollBar>
#include <QTimer>
#include <QVBoxLayout>

#include "ui/AssistantBubble.h"
#include "ui/ConfirmCard.h"
#include "ui/LogCard.h"
#include "ui/RunCard.h"
#include "ui/TypingIndicator.h"

int ChatView::addNotice(const QString& text) {
  const int id = m_nextId++;
  auto* lbl = new QLabel(text, m_canvas);
  lbl->setObjectName(QStringLiteral("noticeLabel"));
  lbl->setWordWrap(true);
  lbl->setAlignment(Qt::AlignCenter);
  lbl->setTextInteractionFlags(Qt::TextSelectableByMouse);
  insertWidget(lbl);
  scrollToBottom();
  return id;
}

int ChatView::addLogCard(const QString& title, const QString& text,
                         bool included) {
  const int id = m_nextId++;
  auto* card = new LogCard(title, text, included, m_canvas);
  insertWidget(wrapWide(card));
  scrollToBottom();
  return id;
}

int ChatView::addConfirmCard(const CommandPlan& plan) {
  const int id = m_nextId++;
  auto* card = new ConfirmCard(plan, m_canvas);
  connect(card, &ConfirmCard::runClicked, this, &ChatView::runRequested);
  insertWidget(wrapWide(card));
  scrollToBottom();
  return id;
}

int ChatView::addRunCard(const QString& title, const QString& subtitle) {
  const int id = m_nextId++;
  auto* card = new RunCard(title, subtitle, m_canvas);
  m_runs.insert(id, card);
  insertWidget(wrapWide(card));
  scrollToBottom();
  return id;
}

void ChatView::appendRunOutput(int id, const QString& chunk) {
  RunCard* card = m_runs.value(id);
  if (card) {
    card->appendOutput(chunk);
  }
}

void ChatView::finishRun(int id, int exitCode, bool aborted) {
  RunCard* card = m_runs.value(id);
  if (card) {
    card->finish(exitCode, aborted);
  }
}

void ChatView::clearAll() {
  m_asst.clear();
  m_chips.clear();
  m_runs.clear();
  m_tools.clear();
  m_wide.clear();
  m_typing = nullptr;
  m_typingRow = nullptr;
  m_lastAsstRow = nullptr;
  m_lastAsst = nullptr;
  while (m_layout->count() > 1) {
    QLayoutItem* item = m_layout->takeAt(0);
    if (QWidget* w = item->widget()) {
      w->deleteLater();
    }
    delete item;
  }
}

void ChatView::scrollToBottom() {
  QTimer::singleShot(0, this, [this]() {
    verticalScrollBar()->setValue(verticalScrollBar()->maximum());
  });
}

void ChatView::showTypingStatus(const QString& text) {
  const bool empty = text.trimmed().isEmpty();
  if (empty && m_typingRow) {
    m_typingRow->setVisible(false);
  }
  if (empty) {
    return;
  }
  if (!m_typing) {
    m_typing = new TypingIndicator(m_canvas);
    m_typingRow = wrapRow(m_typing, 60);
  }
  m_typing->setStatusText(text);
  m_layout->removeWidget(m_typingRow);
  int idx = m_layout->count() - 1;
  if (m_lastAsst && !m_lastAsst->isFinished() && m_lastAsstRow) {
    const int asstIdx = m_layout->indexOf(m_lastAsstRow);
    idx = (asstIdx >= 0) ? asstIdx : idx;
  }
  m_layout->insertWidget(idx, m_typingRow);
  m_typingRow->setVisible(true);
  scrollToBottom();
}
