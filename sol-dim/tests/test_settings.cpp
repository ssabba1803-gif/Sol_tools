#include <QCoreApplication>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>

#include "Check.h"
#include "core/HotkeySpec.h"
#include "core/SettingsStore.h"

using namespace sdim;

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  QTemporaryDir dir;
  CHECK(dir.isValid());
  const QString path = dir.filePath(QStringLiteral("sub/settings.ini"));

  SettingsStore store(path);
  CHECK(store.resolvedPath() == path);
  const DimConfig defaults = store.load();
  CHECK(defaults.darkness == 35);
  CHECK(defaults.preset == ColorPreset::Neutral);
  CHECK(defaults.enabled);
  CHECK(defaults.rules.isEmpty());
  CHECK(defaults.popupHotkey == QStringLiteral("F7"));
  CHECK(defaults.toggleHotkey == QStringLiteral("Ctrl+Alt+D"));
  CHECK(defaults.autostart);

  DimConfig cfg;
  cfg.darkness = 55;
  cfg.preset = ColorPreset::Amber;
  cfg.enabled = false;
  cfg.rules = {Rule{QStringLiteral("chrome.exe"), MatchField::Process},
               Rule{QStringLiteral("회사 웹"), MatchField::Title},
               Rule{QStringLiteral("hwp"), MatchField::Any}};
  cfg.popupHotkey = QStringLiteral("shift+f8");
  cfg.toggleHotkey = QStringLiteral("ctrl+shift+o");
  cfg.autostart = false;
  CHECK(store.save(cfg));
  CHECK(QFile::exists(path));

  SettingsStore reloaded(path);
  const DimConfig back = reloaded.load();
  CHECK(back.darkness == 55);
  CHECK(back.preset == ColorPreset::Amber);
  CHECK(!back.enabled);
  CHECK(back.rules == cfg.rules);
  CHECK(back.rules.at(0).field == MatchField::Process);
  CHECK(back.rules.at(1).field == MatchField::Title);
  CHECK(back.popupHotkey == QStringLiteral("Shift+F8"));
  CHECK(back.toggleHotkey == QStringLiteral("Ctrl+Shift+O"));
  CHECK(!back.autostart);

  DimConfig low = cfg;
  low.darkness = -100;
  low.preset = ColorPreset::Purple;
  CHECK(store.save(low));
  CHECK(reloaded.load().darkness == 10);
  CHECK(reloaded.load().preset == ColorPreset::Purple);

  DimConfig high = cfg;
  high.darkness = 999;
  CHECK(store.save(high));
  CHECK(reloaded.load().darkness == 70);

  // Raw ini with garbage values.
  {
    QSettings raw(path, QSettings::IniFormat);
    raw.beginGroup(QStringLiteral("sol_dim"));
    raw.setValue(QStringLiteral("darkness"), QStringLiteral("abc"));
    raw.setValue(QStringLiteral("preset"), QStringLiteral("rainbow"));
    raw.setValue(QStringLiteral("popupHotkey"), QStringLiteral("banana"));
    raw.setValue(QStringLiteral("toggleHotkey"), QStringLiteral("Ctrl+Alt+D"));
    raw.setValue(QStringLiteral("enabled"), QStringLiteral("maybe"));
    raw.setValue(QStringLiteral("rules"),
                 QStringList{QStringLiteral("  "), QStringLiteral("chrome"),
                             QStringLiteral("chrome"),
                             QStringLiteral("title:"),
                             QStringLiteral("process:msedge.exe")});
    raw.endGroup();
    raw.sync();
  }
  const DimConfig garbled = reloaded.load();
  CHECK(garbled.darkness == 35);
  CHECK(garbled.preset == ColorPreset::Neutral);
  CHECK(garbled.popupHotkey == QStringLiteral("F7"));
  CHECK(garbled.toggleHotkey == QStringLiteral("Ctrl+Alt+D"));
  CHECK(garbled.rules.size() == 2);

  // Conflicting hotkeys stored -> both reset to defaults.
  {
    QSettings raw(path, QSettings::IniFormat);
    raw.beginGroup(QStringLiteral("sol_dim"));
    raw.setValue(QStringLiteral("popupHotkey"), QStringLiteral("Ctrl+Alt+D"));
    raw.setValue(QStringLiteral("toggleHotkey"), QStringLiteral("alt+ctrl+d"));
    raw.endGroup();
    raw.sync();
  }
  const DimConfig conflict = reloaded.load();
  CHECK(conflict.popupHotkey == QStringLiteral("F7"));
  CHECK(conflict.toggleHotkey == QStringLiteral("Ctrl+Alt+D"));
  CHECK(!hotkeysConflict(conflict.popupHotkey, conflict.toggleHotkey));

  // Out of range numeric stored as text.
  {
    QSettings raw(path, QSettings::IniFormat);
    raw.beginGroup(QStringLiteral("sol_dim"));
    raw.setValue(QStringLiteral("darkness"), QStringLiteral("999"));
    raw.endGroup();
    raw.sync();
  }
  CHECK(reloaded.load().darkness == 70);

  // Too many rules are capped.
  DimConfig many = cfg;
  many.rules.clear();
  for (int i = 0; i < 260; ++i) {
    many.rules.append(Rule{QStringLiteral("win%1").arg(i), MatchField::Any});
  }
  CHECK(store.save(many));
  CHECK(reloaded.load().rules.size() == 200);

  // Corrupted file: load still returns defaults.
  const QString badPath = dir.filePath(QStringLiteral("broken.ini"));
  {
    QFile f(badPath);
    CHECK(f.open(QIODevice::WriteOnly));
    f.write("\x00\x01\x02not an ini [[[ === \xff\xfe");
  }
  SettingsStore broken(badPath);
  const DimConfig safe = broken.load();
  CHECK(safe.darkness == 35);
  CHECK(safe.popupHotkey == QStringLiteral("F7"));
  CHECK(safe.rules.isEmpty());

  // sanitizedConfig direct checks.
  DimConfig dirty;
  dirty.darkness = 500;
  dirty.rules = {Rule{QString(), MatchField::Any},
                 Rule{QStringLiteral("x"), MatchField::Any},
                 Rule{QStringLiteral("x"), MatchField::Any}};
  dirty.popupHotkey = QStringLiteral("nope");
  const DimConfig clean = sanitizedConfig(dirty);
  CHECK(clean.darkness == 70);
  CHECK(clean.rules.size() == 1);
  CHECK(clean.popupHotkey == QStringLiteral("F7"));
  return finishTest("sol_dim_settings_tests");
}
