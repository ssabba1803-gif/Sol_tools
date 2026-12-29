#include "ui/ToolCard.h"

#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>

namespace {

QString resultText(const ToolResult& r) {
  if (r.blocked) {
    return QStringLiteral("⛔ 차단됨");
  }
  if (r.cancelled) {
    return QStringLiteral("● 중단됨");
  }
  if (r.timedOut) {
    return QStringLiteral("● 시간 초과");
  }
  if (r.ok) {
    return QStringLiteral("● 완료");
  }
  const bool proc = r.tool == QLatin1String("run") ||
                    r.tool == QLatin1String("run_make");
  if (proc) {
    return QStringLiteral("● 실패 (exit %1)").arg(r.exitCode);
  }
  return QStringLiteral("● 실패");
}

QString resultColor(const ToolResult& r) {
  if (r.blocked || r.timedOut) {
    return QStringLiteral("#F87171");
  }
  if (r.cancelled) {
    return QStringLiteral("#8A8A9A");
  }
  return r.ok ? QStringLiteral("#4ADE80") : QStringLiteral("#F87171");
}

}  // namespace

void ToolCard::setResult(const ToolResult& result) {
  m_run->setVisible(false);
  m_cancel->setVisible(false);
  m_waiting = false;
  m_status->setText(resultText(result));
  m_status->setStyleSheet(QStringLiteral("color:") + resultColor(result) +
                          QStringLiteral(";"));
  const QString logHead = result.output.isEmpty()
                              ? m_detail
                              : m_detail +
                                    QStringLiteral("\n--- 실행 로그 ---\n") +
                                    result.output;
  m_log->setPlainText(logHead);
  if (!result.changedFiles.isEmpty()) {
    m_files->setText(
        QStringLiteral("변경 파일: ") +
        result.changedFiles.join(QStringLiteral(", ")));
  }
  m_undo->setVisible(result.canUndo);
  if (!result.ok && result.tool != QLatin1String("read_file")) {
    setExpanded(true);
  }
}

void ToolCard::setDecided(const QString& status) {
  m_run->setVisible(false);
  m_cancel->setVisible(false);
  m_waiting = false;
  m_status->setText(QStringLiteral("● ") + status);
  m_status->setStyleSheet(QStringLiteral("color:#8A8A9A;"));
}

void ToolCard::setUndone(const QString& message) {
  m_status->setText(QStringLiteral("↩ 되돌림"));
  m_status->setStyleSheet(QStringLiteral("color:#FBBF24;"));
  m_undo->setVisible(false);
  m_log->appendPlainText(message);
}
