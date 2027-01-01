#include "ui/AiChatDrawer.h"

// Snapshot the current mail target when a question is sent. The AI reply may
// arrive after the list selection changed; the confirmation card and [실행]
// must still use the mail(s) that were selected when the question was asked.
void AiChatDrawer::captureAskTarget() {
  m_ask.target = m_target;
  m_ask.ids = m_targetIds;
  m_ask.flagged = m_targetFlagged;
  m_ask.read = m_targetRead;
  m_ask.valid = true;
}
