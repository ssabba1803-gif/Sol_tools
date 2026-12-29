#pragma once

#include <QProcess>
#include <QProcessEnvironment>
#include <QtGlobal>

namespace procutil {

// Minimal allowlisted environment; secrets of the app are never inherited.
QProcessEnvironment minimalEnvironment();
// Platform preparation before QProcess::start (own process group on Unix).
void prepareChild(QProcess& proc);
// Called right after start: assigns the child to a kill-on-close Job
// Object on Windows (no-op elsewhere).
void attachChild(QProcess& proc, qintptr* jobHandle);
// Terminates the whole process tree (group on Unix, job on Windows).
void killTree(QProcess& proc, qintptr jobHandle, bool force);
void releaseJob(qintptr* jobHandle);

}  // namespace procutil
