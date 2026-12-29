#pragma once

#include <QByteArray>
#include <QHash>
#include <QObject>
#include <QProcess>
#include <QString>

#include "agent/AgentTypes.h"

class QTimer;

// Executes Qwen tool calls inside the workspace root with backups + guards.
class AgentTools : public QObject {
  Q_OBJECT
 public:
  explicit AgentTools(QObject* parent = nullptr);
  ~AgentTools() override;

  void setRoot(const QString& dir) { m_root = dir; }
  void setSsh(const QString& host, const QString& pathMap);
  void setAutoMode(bool on) { m_autoMode = on; }
  QString root() const { return m_root; }
  bool isBusy() const { return m_curId >= 0; }
  void run(int toolId, const ToolCall& call);
  void cancel();
  bool undo(int toolId, QString* message);
  QString preview(const ToolCall& call) const;

 signals:
  void finished(int toolId, const ToolResult& result);

 private:
  struct Change {
    QString path;
    QString backup;
    QString rel;
    QByteArray hash;  // SHA-256 of the content we wrote
    bool existed = false;
  };
  ToolResult runRead(const ToolCall& call) const;
  ToolResult runList(const ToolCall& call) const;
  ToolResult runSearch(const ToolCall& call) const;
  ToolResult runWrite(int toolId, const ToolCall& call, bool edit);
  QString previewEdit(const ToolCall& call) const;
  void runCommandTool(int toolId, const ToolCall& call);
  void runMakeTool(int toolId, const ToolCall& call);
  void startProcess(int toolId, const ToolResult& base,
                    const QString& program, const QStringList& args,
                    const QString& workDir, int timeoutMs);
  void onReadyRead();
  void onProcFinished(int code, QProcess::ExitStatus status);
  void onProcError(QProcess::ProcessError err);
  void onTimeout();
  void killSoon();
  void emitFail(int toolId, const ToolCall& call, const QString& msg,
                bool blocked = false);

  QString m_root;
  QString m_sshHost;
  QString m_pathMap;
  bool m_autoMode = false;
  QProcess m_proc;
  QTimer* m_timer = nullptr;
  int m_curId = -1;
  int m_curTimeoutMs = 30000;
  ToolResult m_cur;
  QByteArray m_procOut;
  bool m_outCut = false;
  bool m_cancelled = false;
  bool m_timedOut = false;
  qintptr m_jobHandle = 0;
  QHash<int, Change> m_changes;
};
