#pragma once

#include "core/Types.h"

namespace sdim {

// Persists DimConfig in an INI file (QSettings). An empty iniPath resolves to
// the per-user config directory (QStandardPaths::AppConfigLocation).
class SettingsStore {
 public:
  explicit SettingsStore(const QString& iniPath = QString());
  QString resolvedPath() const { return path_; }
  DimConfig load() const;
  bool save(const DimConfig& cfg) const;

 private:
  QString path_;
};

// Normalises any loaded/user config: clamps ranges, drops invalid rules,
// repairs hotkeys and resolves conflicts. Exposed for tests.
DimConfig sanitizedConfig(DimConfig cfg);

}  // namespace sdim
