#include "Settings.h"

#include <QSettings>

namespace {
constexpr int kMinFont = 9;
constexpr int kMaxFont = 28;
constexpr int kDefaultFont = 13;

QSettings openSettings()
{
    return QSettings(QSettings::IniFormat, QSettings::UserScope,
                     QStringLiteral("ssabba1803"),
                     QStringLiteral("Sol Editor"));
}
}  // namespace

int Settings::fontSize()
{
    QSettings s = openSettings();
    const int value = s.value(QStringLiteral("editor/fontSize"),
                              kDefaultFont).toInt();
    return qBound(kMinFont, value, kMaxFont);
}

void Settings::setFontSize(int px)
{
    QSettings s = openSettings();
    s.setValue(QStringLiteral("editor/fontSize"),
               qBound(kMinFont, px, kMaxFont));
}

QByteArray Settings::geometry()
{
    QSettings s = openSettings();
    return s.value(QStringLiteral("ui/geometry")).toByteArray();
}

void Settings::setGeometry(const QByteArray& geometry)
{
    QSettings s = openSettings();
    s.setValue(QStringLiteral("ui/geometry"), geometry);
}

QString Settings::lastFolder()
{
    QSettings s = openSettings();
    return s.value(QStringLiteral("ui/lastFolder")).toString();
}

void Settings::setLastFolder(const QString& path)
{
    QSettings s = openSettings();
    s.setValue(QStringLiteral("ui/lastFolder"), path);
}

QString Settings::toolboxPath()
{
    QSettings s = openSettings();
    return s.value(QStringLiteral("tools/verilogToolbox")).toString();
}

void Settings::setToolboxPath(const QString& path)
{
    QSettings s = openSettings();
    s.setValue(QStringLiteral("tools/verilogToolbox"), path);
}

QString Settings::shortcutValue(const QString& id)
{
    QSettings s = openSettings();
    return s.value(QStringLiteral("shortcuts/") + id).toString();
}

void Settings::setShortcutValue(const QString& id, const QString& seq)
{
    QSettings s = openSettings();
    s.setValue(QStringLiteral("shortcuts/") + id, seq);
}

void Settings::clearShortcutValues()
{
    QSettings s = openSettings();
    s.remove(QStringLiteral("shortcuts"));
}
