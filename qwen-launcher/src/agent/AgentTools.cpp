#include "agent/AgentTools.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QTimer>

#include "agent/AgentGuard.h"
#include "agent/AgentProcUtil.h"
#include "agent/AgentProtocol.h"
#include "core/CommandPlanner.h"

namespace {

QString previewRun(const ToolCall& call) {
  const QStringList argv = guard::runArgvFromArgs(call.args);
  const QString shown = argv.isEmpty() ? QStringLiteral("(빈 명령)")
                                       : guard::describeArgv(argv);
  return QStringLiteral("실행 명령:\n%1").arg(shown);
}

QString previewMake(const QString& root, const ToolCall& call,
                    const QString& sshHost, const QString& pathMap) {
  const QString target =
      call.args.value(QStringLiteral("target")).toString().trimmed();
  const QString path = call.args.value(QStringLiteral("path")).toString();
  const QString text = target.isEmpty() ? QStringLiteral("make")
                                        : QStringLiteral("make ") + target;
  const CommandPlan plan = cmd::planMake(path.isEmpty() ? root : path, text,
                                         sshHost, pathMap);
  return plan.valid ? plan.display
                    : QStringLiteral("실행할 수 없음: %1").arg(plan.error);
}

}  // namespace

AgentTools::AgentTools(QObject* parent) : QObject(parent) {
  m_proc.setProcessChannelMode(QProcess::MergedChannels);
  connect(&m_proc, &QProcess::readyRead, this, &AgentTools::onReadyRead);
  connect(&m_proc, &QProcess::finished, this, &AgentTools::onProcFinished);
  connect(&m_proc, &QProcess::errorOccurred, this, &AgentTools::onProcError);
  m_timer = new QTimer(this);
  m_timer->setSingleShot(true);
  connect(m_timer, &QTimer::timeout, this, &AgentTools::onTimeout);
}

AgentTools::~AgentTools() {
  if (m_proc.state() != QProcess::NotRunning) {
    procutil::killTree(m_proc, m_jobHandle, true);
    m_proc.waitForFinished(500);
  }
  procutil::releaseJob(&m_jobHandle);
}

void AgentTools::setSsh(const QString& host, const QString& pathMap) {
  m_sshHost = host.trimmed();
  m_pathMap = pathMap.trimmed();
}

void AgentTools::emitFail(int toolId, const ToolCall& call, const QString& msg,
                          bool blocked) {
  ToolResult r;
  r.tool = call.tool;
  r.summary = agentp::toolSummary(call);
  r.blocked = blocked;
  r.ok = false;
  r.detail = blocked ? QStringLiteral("차단됨") : QString();
  r.output = msg;
  r.compressed = msg;
  emit finished(toolId, r);
}

bool AgentTools::undo(int toolId, QString* message) {
  auto say = [message](const QString& m) {
    if (message) {
      *message = m;
    }
  };
  if (!m_changes.contains(toolId)) {
    say(QStringLiteral("되돌릴 변경이 없습니다."));
    return false;
  }
  const Change c = m_changes.take(toolId);
  if (!c.existed) {
    const bool ok = QFile::remove(c.path);
    say(ok ? QStringLiteral("새로 만든 파일을 삭제했습니다: %1").arg(c.rel)
           : QStringLiteral("삭제 실패: %1").arg(c.rel));
    return ok;
  }
  // Refuse when the file was edited again after our change.
  QFile cur(c.path);
  const bool canRead = cur.open(QIODevice::ReadOnly);
  const QByteArray curData = canRead ? cur.readAll() : QByteArray();
  cur.close();
  const bool sameHash = canRead && !c.hash.isEmpty() &&
                        QCryptographicHash::hash(curData,
                                                 QCryptographicHash::Sha256)
                                == c.hash;
  if (!sameHash) {
    say(QStringLiteral(
            "편집 후 파일이 다시 바뀌어 되돌리지 않았습니다(백업 보존됨): %1")
            .arg(c.rel));
    return false;
  }
  QFile bak(c.backup);
  const bool bakOpen = bak.open(QIODevice::ReadOnly);
  const QByteArray old = bakOpen ? bak.readAll() : QByteArray();
  bak.close();
  QSaveFile sf(c.path);
  const bool written = bakOpen && sf.open(QIODevice::WriteOnly) &&
                       sf.write(old) == old.size() && sf.commit();
  if (!written) {
    say(QStringLiteral("되돌리기 실패(백업 보존됨): %1").arg(c.rel));
    return false;
  }
  QFile::remove(c.backup);
  say(QStringLiteral("되돌렸습니다: %1").arg(c.rel));
  return true;
}

QString AgentTools::preview(const ToolCall& call) const {
  if (call.tool == QLatin1String("run")) {
    return previewRun(call);
  }
  if (call.tool == QLatin1String("run_make")) {
    return previewMake(m_root, call, m_sshHost, m_pathMap);
  }
  if (call.tool == QLatin1String("write_file") ||
      call.tool == QLatin1String("edit_file")) {
    return previewEdit(call);
  }
  const QString compact = QString::fromUtf8(
      QJsonDocument(call.args).toJson(QJsonDocument::Compact));
  return agentp::toolSummary(call) + QLatin1Char('\n') +
         agentp::truncateOneLine(compact, 300);
}
