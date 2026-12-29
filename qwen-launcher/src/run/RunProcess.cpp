#include "run/RunProcess.h"

#include <QTimer>

namespace {
constexpr qint64 kMaxOutputBytes = 2 * 1024 * 1024;  // keep last 2MB cap
}  // namespace

RunProcess::RunProcess(QObject* parent) : QObject(parent) {
  m_proc.setProcessChannelMode(QProcess::MergedChannels);
  m_proc.setStandardInputFile(QProcess::nullDevice());
  connect(&m_proc, &QProcess::readyReadStandardOutput, this,
          &RunProcess::onReadyRead);
  connect(&m_proc, &QProcess::readyRead, this, &RunProcess::onReadyRead);
  connect(&m_proc, &QProcess::finished, this,
          &RunProcess::onProcFinished);
  connect(&m_proc, &QProcess::errorOccurred, this,
          &RunProcess::onProcError);
  m_timer = new QTimer(this);
  m_timer->setSingleShot(true);
  connect(m_timer, &QTimer::timeout, this, &RunProcess::onTimeout);
}

void RunProcess::startPlan(const CommandPlan& plan) {
  if (m_running || !plan.valid) {
    return;
  }
  m_aborted = false;
  m_emitted = 0;
  if (!plan.workDir.isEmpty()) {
    m_proc.setWorkingDirectory(plan.workDir);
  }
  m_running = true;
  m_proc.start(plan.program, plan.args);
  if (m_timeoutMs > 0) {
    m_timer->start(m_timeoutMs);
  }
}

void RunProcess::onReadyRead() {
  const QString chunk = QString::fromLocal8Bit(m_proc.readAll());
  if (chunk.isEmpty() || m_emitted >= kMaxOutputBytes) {
    return;
  }
  const qint64 room = kMaxOutputBytes - m_emitted;
  QString out = chunk;
  if (out.size() > room) {
    out = out.left(int(room)) +
          QStringLiteral("\n... (출력 2MB 초과 — 이후 생략)\n");
  }
  m_emitted += out.size();
  emit output(out);
}

void RunProcess::onProcFinished(int code, QProcess::ExitStatus) {
  onReadyRead();
  if (!m_running) {
    return;
  }
  m_running = false;
  m_timer->stop();
  emit finished(code, m_aborted);
}

void RunProcess::onProcError(QProcess::ProcessError err) {
  if (err != QProcess::FailedToStart || !m_running) {
    return;
  }
  m_running = false;
  m_timer->stop();
  emit output(QStringLiteral("실행 실패: %1\n").arg(m_proc.errorString()));
  emit finished(-1, false);
}

void RunProcess::killSoon() {
  QTimer::singleShot(400, this, [this]() {
    if (m_proc.state() != QProcess::NotRunning) {
      m_proc.kill();
    }
  });
}

void RunProcess::stop() {
  if (!m_running) {
    return;
  }
  m_aborted = true;
  m_proc.terminate();
  killSoon();
}

void RunProcess::onTimeout() {
  if (!m_running) {
    return;
  }
  m_aborted = true;
  emit output(QStringLiteral("\n[실행 시간 초과로 중단했습니다]\n"));
  m_proc.terminate();
  killSoon();
}
