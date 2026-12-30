#include "session/ChatSession.h"

#include "agent/AgentRun.h"
#include "agent/AgentTools.h"
#include "core/ChatStore.h"

namespace {
QString makeTitle(const QString& text) {
  QString t = text.simplified();
  if (t.size() > 34) {
    t = t.left(34) + QStringLiteral("…");
  }
  return t.isEmpty() ? QStringLiteral("새 대화") : t;
}
}  // namespace

ChatSession::ChatSession(ChatClient* client, ChatStore* store,
                         QObject* parent)
    : QObject(parent), m_client(client), m_store(store) {
  m_tools = new AgentTools(this);
  m_agent = new AgentRun(m_client, m_tools, this);
  connect(m_agent, &AgentRun::delta, this, &ChatSession::onDelta);
  connect(m_agent, &AgentRun::stepBoundary, this,
          &ChatSession::onStepBoundary);
  connect(m_agent, &AgentRun::finished, this, &ChatSession::onAgentFinished);
  connect(m_agent, &AgentRun::toolAdded, this, &ChatSession::onToolAdded);
  connect(m_agent, &AgentRun::toolUpdated, this, &ChatSession::onToolUpdated);
  connect(m_agent, &AgentRun::toolDecided, this, &ChatSession::onToolDecided);
  connect(m_agent, &AgentRun::notice, this, &ChatSession::notice);
}

void ChatSession::setBusy(bool busy) {
  if (m_busy == busy) {
    return;
  }
  m_busy = busy;
  emit busyChanged(busy);
}

void ChatSession::send(const QString& display, const QString& content,
                       const QStringList& chips, const QStringList& images) {
  Item it{m_nextId++, display, content, chips, images};
  const bool queued = m_streaming || !m_queue.isEmpty();
  m_queue.append(it);
  emit userAdded(it.id, display, chips, queued);
  pump();
}

void ChatSession::pump() {
  if (m_streaming) {
    return;
  }
  if (m_queue.isEmpty()) {
    setBusy(false);
    return;
  }
  const Item it = m_queue.takeFirst();
  emit userDequeued(it.id);
  if (m_convo.id.isEmpty()) {
    m_convo = m_store->create();
  }
  const QVector<ChatMessage> prior = m_convo.messages;
  m_convo.messages.append({QStringLiteral("user"), it.content, it.images});
  if (m_convo.title.isEmpty()) {
    m_convo.title = makeTitle(it.display);
  }
  m_convo.updated = QDateTime::currentDateTime();
  m_currentId = m_nextId++;
  m_currentText.clear();
  m_streaming = true;
  setBusy(true);
  emit assistantStarted(m_currentId);
  if (!m_settings) {
    onAgentFinished(QString(), false, true,
                    QStringLiteral("설정이 없습니다."));
    return;
  }
  m_agent->start(*m_settings, prior, it.content, it.images);
}

void ChatSession::stop() {
  if (!m_streaming) {
    return;
  }
  m_agent->cancel();
}

void ChatSession::resetForSwitch() {
  m_queue.clear();
  m_streaming = false;
  if (m_agent->isActive()) {
    m_agent->abortSilently();
  }
}

ChatSession::~ChatSession() { shutdown(); }

void ChatSession::shutdown() {
  m_queue.clear();
  m_streaming = false;
  m_busy = false;
  if (m_agent) {
    m_agent->shutdown();
  }
}

void ChatSession::discardConversation(const QString& id) {
  if (!id.isEmpty()) {
    m_discarded.insert(id);
  }
  if (id == m_convo.id) {
    resetForSwitch();
    m_convo = Conversation();
    emit conversationLoaded();
  }
}

void ChatSession::newConversation() {
  resetForSwitch();
  m_convo = Conversation();
  emit conversationLoaded();
}

bool ChatSession::loadConversation(const QString& id) {
  if (id.isEmpty() || !m_store) {
    return false;
  }
  Conversation c = m_store->load(id);
  if (c.id.isEmpty()) {
    return false;
  }
  resetForSwitch();
  m_convo = c;
  emit conversationLoaded();
  return true;
}
