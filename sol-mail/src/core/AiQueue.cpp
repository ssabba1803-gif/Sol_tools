#include "core/AiQueue.h"

#include <QTimer>

#include "core/MailDatabase.h"

AiQueue::AiQueue(MailDatabase* db, AiClient* client, QObject* parent)
    : QObject(parent), m_db(db), m_client(client) {
  connect(m_client, &AiClient::classified, this, &AiQueue::onClassified);
}

void AiQueue::enqueue(const QVector<qint64>& mailIds) {
  m_stopping = false;
  for (qint64 id : mailIds) {
    if (!m_queue.contains(id)) {
      m_queue.append(id);
    }
  }
  pump();
}

void AiQueue::resume() {
  m_stopping = false;
  pump();
}

void AiQueue::stop() {
  m_stopping = true;
  m_queue.clear();
  if (m_client) {
    m_client->cancelAll();
  }
}

void AiQueue::pump() {
  if (m_stopping || m_inFlight || !m_db || !m_client) {
    return;
  }
  while (!m_queue.isEmpty()) {
    const qint64 id = m_queue.takeFirst();
    const MailDetail d = m_db->getMail(id);
    const bool eligible = d.row.id > 0 &&
                          d.row.priority == Priority::Unknown &&
                          d.row.aiState == 0;
    if (!eligible) {
      continue;
    }
    m_inFlight = true;
    m_current = id;
    m_client->classifyMail(id, d);
    return;
  }
  emit drained();
}

void AiQueue::onClassified(qint64 id, const Classification& c, bool ok,
                           const QString& error) {
  Q_UNUSED(error);
  if (m_stopping) {
    m_inFlight = false;
    m_current = 0;
    return;
  }
  m_inFlight = false;
  if (id != m_current) {
    return;
  }
  m_current = 0;
  if (ok && c.valid) {
    m_db->updateClassification(id, c, 1);
    emit mailClassified(id, c, true);
  } else {
    m_db->setAiState(id, 2);
    emit mailClassified(id, Classification(), false);
  }
  QTimer::singleShot(0, this, [this]() { pump(); });
}
