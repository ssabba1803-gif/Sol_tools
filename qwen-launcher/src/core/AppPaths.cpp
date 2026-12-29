#include "core/AppPaths.h"

#include <QDir>
#include <QStandardPaths>

namespace qwen {

QString dataDir() {
  const QString env = qEnvironmentVariable("QWEN_LAUNCHER_DATA_DIR");
  if (!env.trimmed().isEmpty()) {
    QDir().mkpath(env);
    return env;
  }
  const QString base =
      QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
  const QString dir = base.isEmpty() ? QStringLiteral("qwen-launcher") : base;
  QDir().mkpath(dir);
  return dir;
}

QString settingsFile() {
  return QDir(dataDir()).filePath(QStringLiteral("settings.ini"));
}

QString conversationsDir() {
  const QString dir = QDir(dataDir()).filePath(QStringLiteral("chats"));
  QDir().mkpath(dir);
  return dir;
}

}  // namespace qwen
