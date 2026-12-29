#include "ui/ChatView.h"

#include <QVBoxLayout>

#include "ui/AssistantBubble.h"
#include "ui/ToolCard.h"

namespace {
void hideParentRow(QWidget* w) {
  if (w && w->parentWidget()) {
    w->parentWidget()->setVisible(false);
  }
}
}  // namespace

int ChatView::addToolCard(int toolId, const QString& summary,
                          const QString& detail, bool confirmNeeded) {
  const int id = m_nextId++;
  auto* card = new ToolCard(toolId, summary, detail, confirmNeeded, m_canvas);
  connect(card, &ToolCard::runClicked, this, &ChatView::toolRunClicked);
  connect(card, &ToolCard::cancelClicked, this,
          &ChatView::toolCancelClicked);
  connect(card, &ToolCard::undoClicked, this, &ChatView::toolUndoClicked);
  m_tools.insert(id, card);
  insertWidget(wrapWide(card));
  scrollToBottom();
  return id;
}

void ChatView::updateToolCard(int viewId, const ToolResult& result) {
  ToolCard* card = m_tools.value(viewId);
  if (card) {
    card->setResult(result);
    scrollToBottom();
  }
}

void ChatView::decideToolCard(int viewId, const QString& status) {
  ToolCard* card = m_tools.value(viewId);
  if (card) {
    card->setDecided(status);
  }
}

void ChatView::undoMarkToolCard(int viewId, const QString& message) {
  ToolCard* card = m_tools.value(viewId);
  if (card) {
    card->setUndone(message);
  }
}

void ChatView::setAssistantText(int id, const QString& text) {
  AssistantBubble* b = m_asst.value(id);
  if (!b) {
    return;
  }
  if (b->text() != text) {
    b->setFullText(text);
  }
}

void ChatView::finishAssistantStep(int id, const QString& cleanedText) {
  AssistantBubble* b = m_asst.value(id);
  if (!b) {
    return;
  }
  if (cleanedText.trimmed().isEmpty()) {
    hideParentRow(b);
    return;
  }
  b->setFullText(cleanedText);
  b->finalize(false, false);
}
