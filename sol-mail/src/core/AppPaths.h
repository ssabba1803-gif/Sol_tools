#pragma once

#include <QString>

namespace apppaths {

// Data folder: explicit override > SOL_MAIL_DATA_DIR > AppDataLocation.
void setDataDirOverride(const QString& dir);
QString dataDir();
QString dbPath();
QString settingsPath();
QString attachmentsDir();
QString credentialsDir();
QString cacheDir();
QString defaultBackupDir();

}  // namespace apppaths
