#include "agent/AgentProcUtil.h"

#include <QStringList>

#ifdef Q_OS_UNIX
#include <csignal>
#include <unistd.h>
#endif
#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace procutil {

QProcessEnvironment minimalEnvironment() {
  const QProcessEnvironment src = QProcessEnvironment::systemEnvironment();
  QProcessEnvironment out;
  static const QStringList allowed = {
      QStringLiteral("PATH"),      QStringLiteral("HOME"),
      QStringLiteral("USER"),      QStringLiteral("LOGNAME"),
      QStringLiteral("TMPDIR"),    QStringLiteral("TEMP"),
      QStringLiteral("TMP"),       QStringLiteral("LANG"),
      QStringLiteral("LC_ALL"),    QStringLiteral("LC_CTYPE"),
      QStringLiteral("SystemRoot"), QStringLiteral("windir"),
      QStringLiteral("ComSpec"),   QStringLiteral("PATHEXT"),
      QStringLiteral("USERPROFILE"), QStringLiteral("HOMEDRIVE"),
      QStringLiteral("HOMEPATH"),  QStringLiteral("APPDATA"),
      QStringLiteral("LOCALAPPDATA"), QStringLiteral("PROGRAMFILES"),
      QStringLiteral("NUMBER_OF_PROCESSORS"),
      QStringLiteral("PROCESSOR_ARCHITECTURE")};
  for (const QString& key : src.keys()) {
    if (allowed.contains(key, Qt::CaseInsensitive)) {
      out.insert(key, src.value(key));
    }
  }
  out.insert(QStringLiteral("PYTHONIOENCODING"), QStringLiteral("utf-8"));
  return out;
}

void prepareChild(QProcess& proc) {
#ifdef Q_OS_UNIX
  proc.setChildProcessModifier([]() { ::setpgid(0, 0); });
#else
  Q_UNUSED(proc);
#endif
}

void attachChild(QProcess& proc, qintptr* jobHandle) {
#ifdef Q_OS_WIN
  if (*jobHandle != 0) {
    CloseHandle(reinterpret_cast<HANDLE>(*jobHandle));
    *jobHandle = 0;
  }
  HANDLE job = CreateJobObjectW(nullptr, nullptr);
  if (job == nullptr) return;
  JOBOBJECT_EXTENDED_LIMIT_INFORMATION info{};
  info.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
  if (!SetInformationJobObject(job, JobObjectExtendedLimitInformation, &info,
                               sizeof(info))) {
    CloseHandle(job);
    return;
  }
  const qint64 pid = proc.processId();
  HANDLE h = pid > 0 ? OpenProcess(PROCESS_SET_QUOTA | PROCESS_TERMINATE,
                                   FALSE, DWORD(pid))
                     : nullptr;
  if (h == nullptr) {
    CloseHandle(job);
    return;
  }
  const bool assigned = AssignProcessToJobObject(job, h) != 0;
  CloseHandle(h);
  if (!assigned) {
    CloseHandle(job);
    return;
  }
  *jobHandle = reinterpret_cast<qintptr>(job);
#else
  Q_UNUSED(proc);
  Q_UNUSED(jobHandle);
#endif
}

void killTree(QProcess& proc, qintptr jobHandle, bool force) {
#ifdef Q_OS_UNIX
  Q_UNUSED(jobHandle);
  const qint64 pid = proc.processId();
  const int sig = force ? SIGKILL : SIGTERM;
  if (pid > 0 && ::kill(-pid_t(pid), sig) == 0) return;
  if (force) {
    proc.kill();
  } else {
    proc.terminate();
  }
#elif defined(Q_OS_WIN)
  if (jobHandle != 0) {
    TerminateJobObject(reinterpret_cast<HANDLE>(jobHandle), 1);
    return;
  }
  if (force) {
    proc.kill();
  } else {
    proc.terminate();
  }
#else
  Q_UNUSED(jobHandle);
  if (force) {
    proc.kill();
  } else {
    proc.terminate();
  }
#endif
}

void releaseJob(qintptr* jobHandle) {
#ifdef Q_OS_WIN
  if (jobHandle != nullptr && *jobHandle != 0) {
    CloseHandle(reinterpret_cast<HANDLE>(*jobHandle));
    *jobHandle = 0;
  }
#else
  Q_UNUSED(jobHandle);
#endif
}

}  // namespace procutil
