#pragma once

#include <QByteArray>
#include <QElapsedTimer>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QObject>
#include <QStringList>

class SseParser;

class ChatClient : public QObject {
  Q_OBJECT
 public:
  explicit ChatClient(QObject* parent = nullptr);
  ~ChatClient() override;

  void streamChat(const QString& baseUrl, const QString& apiKey,
                  const QJsonObject& body);
  void fetchModels(const QString& baseUrl, const QString& apiKey);
  void testConnection(const QString& baseUrl, const QString& apiKey,
                      const QString& modelId = QString());
  void setNetworkOptions(bool bypassProxy, bool allowSelfSigned);
  void abort();
  bool isStreaming() const { return m_reply != nullptr; }
  int requestCount() const { return m_requests; }
  void setStreamTimeoutMs(int ms) { m_streamTimeoutMs = ms; }
  void setAuxTimeoutMs(int ms) { m_auxTimeoutMs = ms; }

 signals:
  void delta(const QString& text);
  void streamFinished(bool aborted);
  void streamError(const QString& message);
  void modelsFetched(const QStringList& ids);
  void modelsError(const QString& message);
  void testFinished(bool ok, int ms, const QString& message);

 private slots:
  void onStreamReadyRead();
  void onStreamFinished();
  void onAuxFinished();
  void onWatchdog();

 private:
  QNetworkRequest makeRequest(const QString& url, const QString& key) const;
  void startAux(const QString& url, const QString& key, int kind);
  void startPostProbe();
  void beginAux(const QNetworkRequest& req, bool post,
                const QByteArray& body, int kind);
  void finishTestConnection(bool ok, int status, int ms, const QString& url,
                            QNetworkReply::NetworkError err,
                            const QString& errStr);
  void finishPostProbe(bool ok, int status, int ms, const QString& url,
                       QNetworkReply::NetworkError err,
                       const QString& errStr, const QByteArray& body);
  void finishFetchModels(bool ok, int status, const QString& url,
                         QNetworkReply::NetworkError err,
                         const QString& errStr, const QByteArray& body);
  void applyNetworkOptions(const QString& url);
  void wireSslIgnore(QNetworkReply* reply);
  void appendTail(const QByteArray& data);
  void finishEarly(bool aborted);
  void noteLength();

  QNetworkAccessManager m_nam;
  QNetworkReply* m_reply = nullptr;
  QNetworkReply* m_aux = nullptr;
  SseParser* m_parser = nullptr;
  class QTimer* m_watchdog = nullptr;
  QElapsedTimer m_auxTimer;
  int m_requests = 0;
  int m_streamTimeoutMs = 75000;  // no-token watchdog (75s)
  int m_auxTimeoutMs = 8000;      // GET /models connect cap
  int m_auxKind = 0;  // 1 = models, 2 = connection test, 3 = POST probe
  bool m_aborted = false;
  bool m_timedOut = false;
  bool m_lengthNoted = false;
  bool m_bypassProxy = true;
  bool m_allowSelfSigned = false;
  bool m_auxTriedPost = false;
  QString m_auxUrl;
  QString m_auxBaseUrl;
  QString m_auxKey;
  QString m_auxModel;
  QByteArray m_rawTail;  // last raw bytes, for server error bodies
  QString m_streamUrl;   // URL of the active stream, for error hints
};
