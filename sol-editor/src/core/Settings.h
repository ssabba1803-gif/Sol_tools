#pragma once

#include <QByteArray>
#include <QString>

namespace Settings {
int fontSize();
void setFontSize(int px);
QByteArray geometry();
void setGeometry(const QByteArray& geometry);
QString lastFolder();
void setLastFolder(const QString& path);
QString toolboxPath();
void setToolboxPath(const QString& path);
QString shortcutValue(const QString& id);
void setShortcutValue(const QString& id, const QString& seq);
void clearShortcutValues();
}  // namespace Settings
