#include "core/AppPaths.h"

#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>

namespace apppaths {

namespace {
QString g_override;

QString ensure(const QString& path) {
  QDir().mkpath(path);
  return path;
}
}  // namespace

void setDataDirOverride(const QString& dir) {
  g_override = dir.trimmed();
}

QString dataDir() {
  if (!g_override.isEmpty()) {
    return ensure(g_override);
  }
  const QString env = qEnvironmentVariable("SOL_MAIL_DATA_DIR").trimmed();
  if (!env.isEmpty()) {
    return ensure(env);
  }
  const QString base =
      QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
  return ensure(base.isEmpty() ? QStringLiteral(".sol-mail") : base);
}

QString dbPath() {
  return QDir(dataDir()).filePath(QStringLiteral("sol-mail.db"));
}

QString settingsPath() {
  return QDir(dataDir()).filePath(QStringLiteral("settings.ini"));
}

QString attachmentsDir() {
  return ensure(QDir(dataDir()).filePath(QStringLiteral("attachments")));
}

QString credentialsDir() {
  return ensure(QDir(dataDir()).filePath(QStringLiteral("credentials")));
}

QString cacheDir() {
  return ensure(QDir(dataDir()).filePath(QStringLiteral("cache")));
}

QString defaultBackupDir() {
  return QDir(dataDir()).filePath(QStringLiteral("backup"));
}

}  // namespace apppaths
