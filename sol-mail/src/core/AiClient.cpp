#include "core/AiClient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

#include "core/UrlPolicy.h"

AiClient::AiClient(QObject* parent) : QObject(parent) {}

AiClient::~AiClient() {
  cancelAll();
}

void AiClient::setConfig(const AppSettings& s) {
  m_cfg = s;
  m_cfg.timeoutSec = AppSettings::clampTimeout(s.timeoutSec);
}

QNetworkRequest AiClient::makeRequest(const QString& url) const {
  QNetworkRequest req{QUrl(url)};
  req.setRawHeader("Content-Type", "application/json");
  const QString key = m_cfg.apiKey.trimmed();
  if (!key.isEmpty()) {
    req.setRawHeader("Authorization", "Bearer " + key.toUtf8());
  }
  req.setTransferTimeout(0);
  req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                   QNetworkRequest::ManualRedirectPolicy);
  return req;
}

void AiClient::emitFailure(Kind kind, qint64 mailId, const QString& question,
                           const QString& error) {
  if (kind == Classify) {
    emit classified(mailId, Classification(), false, error);
    return;
  }
  if (kind == Search) {
    emit searchParsed(AiSearchIntent(), false, error, question);
    return;
  }
  if (kind == Models) {
    emit modelsError(error);
    return;
  }
  if (kind == Chat) {
    emit chatFinished(false, 0, error);
    return;
  }
  if (kind == Assist) {
    emit chatAssistFinished(false, 0, error);
    return;
  }
  emit testFinished(false, 0, error);
}

void AiClient::failAsync(Kind kind, qint64 mailId, const QString& question,
                         const QString& error) {
  QTimer::singleShot(0, this, [this, kind, mailId, question, error]() {
    emitFailure(kind, mailId, question, error);
  });
}

void AiClient::postChat(Kind kind, qint64 mailId, const QString& question,
                        const QString& system, const QString& user) {
  const QString cfgErr = urlpolicy::checkBaseUrl(m_cfg.baseUrl);
  if (!cfgErr.isEmpty()) {
    failAsync(kind, mailId, question, cfgErr);
    return;
  }
  if (m_cfg.modelId.trimmed().isEmpty()) {
    failAsync(kind, mailId, question, QStringLiteral("Model ID가 비어 있습니다."));
    return;
  }
  QJsonObject sysMsg;
  sysMsg.insert(QStringLiteral("role"), QStringLiteral("system"));
  sysMsg.insert(QStringLiteral("content"), system);
  QJsonObject userMsg;
  userMsg.insert(QStringLiteral("role"), QStringLiteral("user"));
  userMsg.insert(QStringLiteral("content"), user);
  QJsonArray messages;
  messages.append(sysMsg);
  messages.append(userMsg);
  QJsonObject kw;
  kw.insert(QStringLiteral("enable_thinking"), m_cfg.thinking);
  QJsonObject root;
  root.insert(QStringLiteral("model"), m_cfg.modelId.trimmed());
  root.insert(QStringLiteral("messages"), messages);
  root.insert(QStringLiteral("temperature"), m_cfg.temperature);
  root.insert(QStringLiteral("max_tokens"),
              qBound(16, m_cfg.maxTokens, 4096));
  root.insert(QStringLiteral("stream"), false);
  root.insert(QStringLiteral("enable_thinking"), m_cfg.thinking);
  root.insert(QStringLiteral("chat_template_kwargs"), kw);
  const QByteArray payload =
      QJsonDocument(root).toJson(QJsonDocument::Compact);
  const QString url = urlpolicy::chatCompletionsUrl(m_cfg.baseUrl);
  ++m_requests;
  QNetworkReply* reply = m_nam.post(makeRequest(url), payload);
  addPending(reply, kind, mailId, question);
}

void AiClient::getJson(Kind kind, const QString& url, const QString& question) {
  const QString cfgErr = urlpolicy::checkBaseUrl(m_cfg.baseUrl);
  if (!cfgErr.isEmpty()) {
    failAsync(kind, 0, question, cfgErr);
    return;
  }
  ++m_requests;
  QNetworkReply* reply = m_nam.get(makeRequest(url));
  addPending(reply, kind, 0, question);
}

void AiClient::cancelAll() {
  QList<QNetworkReply*> replies;
  for (const Pending& p : m_pending) {
    replies.append(p.reply);
  }
  for (QNetworkReply* r : replies) {
    if (!r) {
      continue;
    }
    r->setProperty("solAborted", true);
    r->abort();
  }
}
