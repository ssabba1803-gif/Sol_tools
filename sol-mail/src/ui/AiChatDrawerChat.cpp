#include "ui/AiChatDrawer.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QUrl>
namespace {

QString latencyText(int ms) {
  if (ms < 0) {
    return QString();
  }
  if (ms >= 1000) {
    return QStringLiteral(" (응답 %1초)").arg(ms / 1000.0, 0, 'f', 1);
  }
  return QStringLiteral(" (응답 %1ms)").arg(ms);
}

}  // namespace
void AiChatDrawer::setAiAvailable(bool available) { m_aiAvailable = available; }

// One-line transparency: which model receives what, and that attachments
// themselves are never uploaded (only the body excerpt is).
void AiChatDrawer::setModelInfo(const QString& modelId,
                                const QString& baseUrl) {
  const QString url = baseUrl.trimmed();
  if (url.isEmpty()) {
    m_modelInfo->setText(
        QStringLiteral("AI: 미설정 — 로컬 검색만 가능 · 외부 전송 없음"));
    return;
  }
  const QUrl u(url);
  QString host = u.host();
  if (host.isEmpty()) {
    host = url;
  }
  if (u.port() > 0) {
    host += QStringLiteral(":%1").arg(u.port());
  }
  const QString model = modelId.trimmed().isEmpty()
                            ? QStringLiteral("(모델 미지정)")
                            : modelId.trimmed();
  m_modelInfo->setText(
      QStringLiteral("AI: %1 @ %2 · 전송: 선택 메일 제목·발신자·본문 발췌 "
                     "(첨부 본문 미전송)")
          .arg(model, host));
}

void AiChatDrawer::setBusy(bool busy) {
  m_busy = busy;
  if (m_send) {
    m_send->setEnabled(!busy);
  }
  if (m_input) {
    m_input->setEnabled(!busy);
  }
}

void AiChatDrawer::showGreeting() {
  if (m_greeted) {
    return;
  }
  m_greeted = true;
  appendSystem(QStringLiteral(
      "Sol Mail AI 채팅 — 선택한 메일 요약·할 일·답장 초안(복사만), "
      "자연어 메일 검색, 그리고 실행 전 확인을 거치는 명령을 돕습니다."));
  if (!m_aiAvailable) {
    appendSystem(QStringLiteral(
        "AI가 아직 설정되지 않았습니다 — ⚙ 설정 → AI (LLM)에 Base URL·"
        "Model ID를 넣으세요. 지금도 '검색 키워드'처럼 입력하면 로컬 "
        "FTS5 검색을 제안합니다."));
  }
}

void AiChatDrawer::appendUser(const QString& text) {
  m_log->appendPlainText(QStringLiteral("나  ") + text);
  m_history.append(QStringLiteral("나: ") + text.left(200));
  while (m_history.size() > 6) {
    m_history.removeFirst();
  }
}

void AiChatDrawer::appendAi(const QString& text, int ms) {
  m_log->appendPlainText(QStringLiteral("AI  ") + text + latencyText(ms));
  m_lastReply = text;
  m_history.append(QStringLiteral("AI: ") + text.left(300));
  while (m_history.size() > 6) {
    m_history.removeFirst();
  }
}

void AiChatDrawer::appendSystem(const QString& text) {
  m_log->appendPlainText(QStringLiteral("·  ") + text);
}

QString AiChatDrawer::historyText() const {
  return m_history.join(QLatin1Char('\n'));
}

void AiChatDrawer::onSend() {
  const QString text = m_input->text().trimmed();
  if (text.isEmpty() || m_busy) {
    return;
  }
  m_input->clear();
  appendUser(text);
  captureAskTarget();
  if (m_aiAvailable) {
    setBusy(true);
    emit questionAsked(text);
    return;
  }
  const AiChatAction local = aichat::localSearchAction(text);
  if (local.valid && local.allowed) {
    appendSystem(QStringLiteral("AI 미설정 — 로컬 키워드 검색으로 제안합니다."));
    presentAction(local);
    return;
  }
  appendSystem(QStringLiteral(
      "AI가 설정되지 않았습니다 — ⚙ 설정 → AI (LLM)에서 Base URL·Model ID를 "
      "입력하세요. 로컬 검색은 '검색 키워드'처럼 입력하세요."));
}

void AiChatDrawer::presentReply(const QString& content, int ms) {
  setBusy(false);
  const AiChatReply r = aichat::parseReply(content);
  if (!r.text.isEmpty()) {
    appendAi(r.text, ms);
  }
  if (!r.action.valid) {
    return;
  }
  if (!r.action.allowed) {
    appendSystem(QStringLiteral("⛔ ") + r.action.blockReason);
    return;
  }
  presentAction(r.action);
}

void AiChatDrawer::onCopy() {
  if (m_lastReply.isEmpty()) {
    return;
  }
  QGuiApplication::clipboard()->setText(m_lastReply);
  appendSystem(QStringLiteral("마지막 AI 응답을 클립보드에 복사했습니다."));
}
