#pragma once

#include <QObject>
#include <QVector>

#include "core/AiClient.h"
#include "core/MailTypes.h"

class MailDatabase;

// Background serial queue: only new (unclassified) mails are sent to local
// Qwen, one request at a time. With no Base URL the queue stays idle and
// every read/search/backup feature keeps working.
class AiQueue : public QObject {
  Q_OBJECT
 public:
  AiQueue(MailDatabase* db, AiClient* client, QObject* parent = nullptr);
  void enqueue(const QVector<qint64>& mailIds);
  void stop();
  void resume();
  int pendingCount() const { return int(m_queue.size()); }
  bool isBusy() const { return m_inFlight || !m_queue.isEmpty(); }

 signals:
  void mailClassified(qint64 id, const Classification& c, bool ok);
  void drained();

 private slots:
  void onClassified(qint64 id, const Classification& c, bool ok,
                    const QString& error);

 private:
  void pump();
  MailDatabase* m_db = nullptr;
  AiClient* m_client = nullptr;
  QVector<qint64> m_queue;
  bool m_inFlight = false;
  bool m_stopping = false;
  qint64 m_current = 0;
};
