#pragma once

#include <QString>
#include <QVector>

// Windows Explorer right-click registration under HKCU\Software\Classes
// (no administrator rights): "*" file, "Directory" folder and
// "Directory\Background" empty folder space.
struct ContextMenuCommand {
    QString keyPath;  // registry key below HKCU\Software\Classes
    QString label;    // menu caption
    QString command;  // command line (default value of the command subkey)
    QString icon;     // optional Icon value
};

// Builds the three "Sol Editor로 열기" entries for the given executable.
QVector<ContextMenuCommand> contextMenuCommands(const QString& exePath,
                                                const QString& iconPath);

// Quotes the executable and appends the placeholder ("%1" or "%V").
QString contextMenuCommandLine(const QString& exePath,
                               const QString& placeholder);

// True when the entries currently exist in the current user's registry.
bool contextMenuRegistered();

// Adds or removes the entries. Returns false with a reason on failure
// (always false on non-Windows platforms).
bool setContextMenuRegistered(bool enable, const QString& exePath,
                              const QString& iconPath, QString* error);
