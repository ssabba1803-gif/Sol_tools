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
