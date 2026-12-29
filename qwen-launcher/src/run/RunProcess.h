#pragma once

#include <QObject>
#include <QProcess>
#include <QString>

#include "core/CommandPlanner.h"

class QTimer;

class RunProcess : public QObject {
  Q_OBJECT
 public:
  explicit RunProcess(QObject* parent = nullptr);

  bool isRunning() const { return m_running; }
  void setTimeoutMs(int ms) { m_timeoutMs = ms; }
  int timeoutMs() const { return m_timeoutMs; }
  void startPlan(const CommandPlan& plan);
  void stop();

 signals:
  void output(const QString& chunk);
  void finished(int exitCode, bool aborted);

 private slots:
  void onReadyRead();
  void onProcFinished(int code, QProcess::ExitStatus status);
  void onProcError(QProcess::ProcessError err);
  void onTimeout();

 private:
  void killSoon();

  QProcess m_proc;
  QTimer* m_timer = nullptr;
  bool m_running = false;
  bool m_aborted = false;
  int m_timeoutMs = 30 * 60 * 1000;  // default cap 30 min
  qint64 m_emitted = 0;
};
