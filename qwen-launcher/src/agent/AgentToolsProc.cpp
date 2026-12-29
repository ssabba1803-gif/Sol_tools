#include "agent/AgentTools.h"

#include <QTimer>

#include "agent/AgentProtocol.h"
#include "core/LogExtractor.h"
#include "core/TextDecode.h"

namespace {

constexpr qint64 kMaxRawOut = 2 * 1024 * 1024;
constexpr qsizetype kCardOutCap = 64 * 1024;

}  // namespace

void AgentTools::startProcess(int toolId, const ToolResult& base,
                              const QString& program, const QStringList& args,
                              const QString& workDir, int timeoutMs) {
  m_curId = toolId;
  m_cur = base;
  m_curTimeoutMs = timeoutMs;
  m_procOut.clear();
  m_outCut = false;
  m_cancelled = false;
  m_timedOut = false;
  m_proc.setWorkingDirectory(workDir);
  QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
  env.insert(QStringLiteral("PYTHONIOENCODING"), QStringLiteral("utf-8"));
  m_proc.setProcessEnvironment(env);
  m_proc.start(program, args);
  m_timer->start(timeoutMs);
}

void AgentTools::onReadyRead() {
  const QByteArray chunk = m_proc.readAll();
  if (chunk.isEmpty() || m_outCut) {
    return;
  }
  if (m_procOut.size() + chunk.size() > kMaxRawOut) {
    m_procOut += chunk.left(int(kMaxRawOut - m_procOut.size()));
    m_outCut = true;
    return;
  }
  m_procOut += chunk;
}

void AgentTools::onProcFinished(int code, QProcess::ExitStatus) {
  onReadyRead();
  m_timer->stop();
  if (m_curId < 0) {
    return;
  }
  const int id = m_curId;
  m_curId = -1;
  ToolResult r = m_cur;
  r.exitCode = code;
  r.cancelled = m_cancelled;
  r.timedOut = m_timedOut;
  r.ok = (code == 0) && !m_cancelled && !m_timedOut;
  QString out = textx::decodeBytes(m_procOut);
  if (m_outCut) {
    out += QStringLiteral("\n... (출력 2MB 초과 — 이후 생략)\n");
  }
  if (m_timedOut) {
    out += QStringLiteral("\n[시간 초과(%1초)로 중단했습니다]\n")
               .arg(m_curTimeoutMs / 1000);
  }
  if (m_cancelled) {
    out += QStringLiteral("\n[사용자가 중단했습니다]\n");
  }
  const bool makeFail = r.tool == QLatin1String("run_make") && !r.ok &&
                        !r.cancelled;
  const LogExcerpt ex =
      makeFail ? logx::extractText(out, 40, 3000) : LogExcerpt{};
  const bool hasMakeErr = makeFail && ex.hits > 0;
  r.compressed = hasMakeErr
                     ? QStringLiteral("[make 에러 발췌]\n") + ex.text
                     : agentp::compressOutput(out, 6000);
  r.output = agentp::safeLeft(out, int(kCardOutCap));
  if (out.size() > kCardOutCap) {
    r.output += QStringLiteral("\n... (카드 표시 생략)");
  }
  emit finished(id, r);
}

void AgentTools::onProcError(QProcess::ProcessError err) {
  if (err != QProcess::FailedToStart || m_curId < 0) {
    return;
  }
  const int id = m_curId;
  m_curId = -1;
  m_timer->stop();
  ToolResult r = m_cur;
  r.ok = false;
  const QString msg =
      QStringLiteral("실행 실패: %1").arg(m_proc.errorString());
  r.output = msg;
  r.compressed = msg;
  emit finished(id, r);
}

void AgentTools::onTimeout() {
  if (m_curId < 0) {
    return;
  }
  m_timedOut = true;
  m_proc.terminate();
  killSoon();
}

void AgentTools::killSoon() {
  const int id = m_curId;
  QTimer::singleShot(400, this, [this, id]() {
    if (m_curId == id && m_proc.state() != QProcess::NotRunning) {
      m_proc.kill();
    }
  });
}

void AgentTools::cancel() {
  if (m_curId < 0) {
    return;
  }
  m_cancelled = true;
  m_timer->stop();
  m_proc.terminate();
  killSoon();
}
