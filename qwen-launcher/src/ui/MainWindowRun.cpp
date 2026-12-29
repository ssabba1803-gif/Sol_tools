#include "ui/MainWindow.h"

#include "core/LogExtractor.h"
#include "run/RunProcess.h"
#include "session/ChatSession.h"
#include "ui/ChatView.h"
#include "ui/InputBar.h"

void MainWindow::runMakeRequest(const QString& text,
                                const QStringList& detected,
                                const QStringList& chips) {
  m_chat->addUserMessage(text, chips, false);
  const QString path = detected.isEmpty() ? QString() : detected.first();
  const CommandPlan plan =
      cmd::planMake(path, text, m_settings.sshHost, m_settings.pathMap);
  if (!plan.valid) {
    m_chat->addNotice(QStringLiteral("실행할 수 없습니다 · %1").arg(
        plan.error));
    return;
  }
  if (m_settings.autoMode) {
    onRunRequested(plan);
    return;
  }
  m_chat->addConfirmCard(plan);
}

void MainWindow::onRunRequested(const CommandPlan& plan) {
  if (m_run && m_run->isRunning()) {
    m_chat->addNotice(QStringLiteral("이미 실행 중입니다. ■ 중단 후 시도하세요"));
    return;
  }
  m_run = new RunProcess(this);
  connect(m_run, &RunProcess::output, this, &MainWindow::onRunOutput);
  connect(m_run, &RunProcess::finished, this, &MainWindow::onRunFinished);
  m_runOutput.clear();
  const QString title = plan.target.isEmpty()
                            ? QStringLiteral("make 실행")
                            : QStringLiteral("make %1 실행").arg(plan.target);
  m_runCardId = m_chat->addRunCard(title, plan.display);
  m_run->startPlan(plan);
  updateBusy();
  updateActivity();
}

void MainWindow::onRunOutput(const QString& chunk) {
  m_runOutput += chunk;
  m_chat->appendRunOutput(m_runCardId, chunk);
}

void MainWindow::onRunFinished(int code, bool aborted) {
  m_chat->finishRun(m_runCardId, code, aborted);
  if (m_run) {
    m_run->deleteLater();
    m_run = nullptr;
  }
  updateBusy();
  updateActivity();
  if (aborted || code == 0) {
    return;
  }
  const LogExcerpt ex = logx::extractText(m_runOutput, 40, 3000);
  if (ex.hits <= 0) {
    m_chat->addNotice(QStringLiteral("실행 실패 (exit %1)").arg(code));
    return;
  }
  m_chat->addNotice(
      QStringLiteral("실행 실패 — 에러 %1건을 Qwen에 자동 분석 요청")
          .arg(ex.hits));
  const QString content =
      QStringLiteral("make 실행이 실패했습니다 (exit %1).\n\n"
                     "[실행 출력 에러 발췌]\n%2")
          .arg(code)
          .arg(ex.text);
  m_session->send(QStringLiteral("실행 실패 — 에러 로그 분석 요청"),
                  content, {});
}
