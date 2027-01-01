#pragma once

#include <QElapsedTimer>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QObject>
#include <QStringList>
#include <QVector>

#include "core/AiClassifyParser.h"
#include "core/AppSettings.h"
#include "core/MailTypes.h"

class QTimer;

// OpenAI-compatible local Qwen client (same settings as Sol Chat).
// Thinking is OFF by default, HTTP status is verified explicitly and every
// request has a clamped timeout + safe cancellation.
class AiClient : public QObject {
  Q_OBJECT
 public:
  explicit AiClient(QObject* parent = nullptr);
  ~AiClient() override;
  void setConfig(const AppSettings& s);
  const AppSettings& config() const { return m_cfg; }

  void classifyMail(qint64 mailId, const MailDetail& mail);
  void parseSearch(const QString& question);
  void fetchModels();
  void testConnection();
  // Mini test chat in the AI settings tab (same POST-only proxy rules).
  void chatTest(const QString& question);
  // v1.5 main-window AI chat (context + history prompt, JSON reply).
  void chatAssist(const QString& userPrompt);
  void cancelAll();
  bool isBusy() const { return !m_pending.isEmpty(); }
  int requestCount() const { return m_requests; }

 signals:
  void classified(qint64 mailId, const Classification& c, bool ok,
                  const QString& error);
  void searchParsed(const AiSearchIntent& intent, bool ok,
                    const QString& error, const QString& question);
  void modelsFetched(const QStringList& ids);
  void modelsError(const QString& msg);
  void testFinished(bool ok, int ms, const QString& msg);
  void chatFinished(bool ok, int ms, const QString& msg);
  void chatAssistFinished(bool ok, int ms, const QString& content);

 private:
  enum Kind { Classify, Search, Models, Test, Chat, Assist };
  struct Pending {
    QNetworkReply* reply = nullptr;
    QTimer* timer = nullptr;
    Kind kind = Classify;
    qint64 mailId = 0;
    QString question;
    QElapsedTimer clock;
  };
  void addPending(QNetworkReply* reply, Kind kind, qint64 mailId,
                  const QString& question);
  void postChat(Kind kind, qint64 mailId, const QString& question,
                const QString& system, const QString& user);
  void getJson(Kind kind, const QString& url, const QString& question);
  void failAsync(Kind kind, qint64 mailId, const QString& question,
                 const QString& error);
  void emitFailure(Kind kind, qint64 mailId, const QString& question,
                   const QString& error);
  void onReplyFinished(QNetworkReply* reply);
  QNetworkRequest makeRequest(const QString& url) const;
  QString extractContent(const QByteArray& body) const;
  QStringList parseModelIds(const QByteArray& body) const;
  void finishModels(const QStringList& ids, const QString& error);

  QNetworkAccessManager m_nam;
  AppSettings m_cfg;
  QVector<Pending> m_pending;
  int m_requests = 0;
};
