#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

void MainWindow::onTestLlm(const QString& baseUrl, const QString& apiKey) {
  AppSettings cfg = m_settings;
  cfg.baseUrl = baseUrl;
  cfg.apiKey = apiKey;
  m_ai.setConfig(cfg);
  m_drawer->setLlmStatus(true, QStringLiteral("연결 테스트 중…"));
  m_ai.testConnection();
}

void MainWindow::onFetchModels(const QString& baseUrl, const QString& apiKey) {
  AppSettings cfg = m_settings;
  cfg.baseUrl = baseUrl;
  cfg.apiKey = apiKey;
  m_ai.setConfig(cfg);
  m_drawer->setModelsStatus(QStringLiteral("모델 목록 불러오는 중…"), true);
  m_ai.fetchModels();
}

// Mini test chat in ⚙ → AI (LLM): real POST /v1/chat/completions so the user
// sees an actual reply, its latency and the reason of any failure.
void MainWindow::onChatTest(const QString& question) {
  const QString q = question.trimmed();
  if (q.isEmpty()) {
    return;
  }
  AppSettings cfg = mergedSettings(m_drawer->collect());
  m_ai.setConfig(cfg);
  m_drawer->appendChatLine(QStringLiteral("나"), q);
  m_drawer->setChatBusy(true);
  m_ai.chatTest(q);
}

void MainWindow::onChatReply(bool ok, int ms, const QString& msg) {
  m_drawer->setChatBusy(false);
  const QString latency = ms >= 1000
                              ? QStringLiteral("%1초").arg(ms / 1000.0, 0, 'f',
                                                           1)
                              : QStringLiteral("%1ms").arg(ms);
  if (ok) {
    m_drawer->appendChatLine(QStringLiteral("AI"),
                             QStringLiteral("%1  (응답 %2)").arg(msg, latency));
    m_drawer->setLlmStatus(
        true, QStringLiteral("연결 OK — 응답 %1").arg(latency));
    return;
  }
  m_drawer->appendChatLine(QStringLiteral("오류 —"), msg);
  m_drawer->setLlmStatus(false, msg);
}

void MainWindow::onLlmModels(const QStringList& ids) {
  m_drawer->setModels(ids);
}

void MainWindow::onLlmModelsError(const QString& msg) {
  m_drawer->setModelsStatus(msg, false);
}

void MainWindow::onLlmTestFinished(bool ok, int ms, const QString& msg) {
  Q_UNUSED(ms);
  m_drawer->setLlmStatus(ok, msg);
}
