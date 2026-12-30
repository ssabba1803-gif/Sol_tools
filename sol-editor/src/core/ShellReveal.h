#pragma once

#include <QString>

// Opens the system file manager at the folder that contains path.
// On Windows a file is selected in Explorer (explorer.exe /select);
// on Linux the folder opens with xdg-open. Returns false if the path
// does not exist or could not be opened.
bool revealInFileManager(const QString& path);
