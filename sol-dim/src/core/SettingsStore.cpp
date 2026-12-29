#include "core/SettingsStore.h"

#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>

#include "core/DimColor.h"
#include "core/HotkeySpec.h"
#include "core/RuleMatcher.h"

namespace sdim {
namespace {

constexpr int kMaxRules = 200;

int readDarkness(const QVariant& v) {
  if (!v.isValid()) return kDefaultDarkness;
  bool ok = false;
  const int n = v.toString().trimmed().toInt(&ok);
  if (!ok) return kDefaultDarkness;
  return clampDarkness(n);
}

QString readHotkey(const QVariant& v, const QString& fallback) {
  if (!v.isValid()) return fallback;
  const HotkeySpec s = parseHotkey(v.toString());
  return s.valid ? s.canonical : fallback;
}

QList<Rule> readRules(const QVariant& v) {
  QList<Rule> out;
  for (const QString& line : v.toStringList()) {
    const Rule r = parseRule(line);
    if (!ruleValid(r) || containsRule(out, r)) continue;
    out.append(r);
    if (out.size() >= kMaxRules) break;
  }
  return out;
}

}  // namespace

DimConfig sanitizedConfig(DimConfig cfg) {
  cfg.darkness = clampDarkness(cfg.darkness);
  if (cfg.preset != ColorPreset::Amber &&
      cfg.preset != ColorPreset::Purple) {
    cfg.preset = ColorPreset::Neutral;
  }
  cfg.rules = validRules(cfg.rules);
  if (cfg.rules.size() > kMaxRules) cfg.rules = cfg.rules.mid(0, kMaxRules);
  const HotkeySpec p = parseHotkey(cfg.popupHotkey);
  const HotkeySpec t = parseHotkey(cfg.toggleHotkey);
  cfg.popupHotkey = p.valid ? p.canonical : QStringLiteral("F7");
  cfg.toggleHotkey = t.valid ? t.canonical : QStringLiteral("Ctrl+Alt+D");
  if (hotkeysConflict(cfg.popupHotkey, cfg.toggleHotkey)) {
    cfg.popupHotkey = QStringLiteral("F7");
    cfg.toggleHotkey = QStringLiteral("Ctrl+Alt+D");
  }
  return cfg;
}

SettingsStore::SettingsStore(const QString& iniPath) : path_(iniPath) {
  if (!path_.isEmpty()) return;
  QString dir = QStandardPaths::writableLocation(
      QStandardPaths::AppConfigLocation);
  if (dir.isEmpty()) {
    dir = QDir::homePath() + QStringLiteral("/.config/sol-dim");
  }
  path_ = dir + QStringLiteral("/settings.ini");
}

DimConfig SettingsStore::load() const {
  DimConfig cfg;
  QSettings s(path_, QSettings::IniFormat);
  s.beginGroup(QStringLiteral("sol_dim"));
  cfg.darkness = readDarkness(s.value(QStringLiteral("darkness")));
  cfg.preset = presetFromId(
      s.value(QStringLiteral("preset"), presetId(cfg.preset)).toString());
  cfg.enabled = s.value(QStringLiteral("enabled"), cfg.enabled).toBool();
  cfg.popupHotkey = readHotkey(s.value(QStringLiteral("popupHotkey")),
                               cfg.popupHotkey);
  cfg.toggleHotkey = readHotkey(s.value(QStringLiteral("toggleHotkey")),
                                cfg.toggleHotkey);
  cfg.autostart = s.value(QStringLiteral("autostart"), cfg.autostart).toBool();
  cfg.rules = readRules(s.value(QStringLiteral("rules")));
  s.endGroup();
  return sanitizedConfig(cfg);
}

bool SettingsStore::save(const DimConfig& cfg) const {
  const DimConfig clean = sanitizedConfig(cfg);
  const QString dir = QFileInfo(path_).absolutePath();
  if (!dir.isEmpty()) QDir().mkpath(dir);
  QSettings s(path_, QSettings::IniFormat);
  s.beginGroup(QStringLiteral("sol_dim"));
  s.setValue(QStringLiteral("version"), 1);
  s.setValue(QStringLiteral("darkness"), clean.darkness);
  s.setValue(QStringLiteral("preset"), presetId(clean.preset));
  s.setValue(QStringLiteral("enabled"), clean.enabled);
  s.setValue(QStringLiteral("popupHotkey"), clean.popupHotkey);
  s.setValue(QStringLiteral("toggleHotkey"), clean.toggleHotkey);
  s.setValue(QStringLiteral("autostart"), clean.autostart);
  QStringList lines;
  for (const Rule& r : clean.rules) lines << serializeRule(r);
  s.setValue(QStringLiteral("rules"), lines);
  s.endGroup();
  s.sync();
  return s.status() == QSettings::NoError;
}

}  // namespace sdim
