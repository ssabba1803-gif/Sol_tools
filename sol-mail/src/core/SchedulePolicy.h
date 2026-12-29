#pragma once

#include <QString>

#include "core/AppSettings.h"

namespace schedule {

// Latest scheduled backup time <= nowMs for the configured period/time.
qint64 lastDueBefore(const AppSettings& s, qint64 nowMs);
// A backup is due when a scheduled run was missed (PC off at midnight):
// the next run backs up everything since last_backup_at in one go.
bool backupDue(const AppSettings& s, qint64 lastBackupMs, qint64 nowMs);
QString nextBackupAt(const AppSettings& s, qint64 fromMs);
QString backupSchtasksCommand(const AppSettings& s, const QString& exePath);
QString weeklySchtasksCommand(const AppSettings& s, const QString& exePath);
bool applyWindowsTasks(const AppSettings& s, const QString& exePath,
                       QString* msg);

}  // namespace schedule
