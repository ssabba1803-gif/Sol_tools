#pragma once

#include <QString>
#include <QVector>

#include "core/MailSource.h"

// Classic Outlook COM bridge. Windows builds use OutlookComWin.cpp; other
// platforms link OutlookComStub.cpp so the plugin interface stays uniform.
namespace outlookcom {

bool available();
bool test(QString* err);
QVector<RawMail> fetch(qint64 sinceMs, const FolderPolicy& policy,
                       QString* err, ProgressCallback progress = {});
bool openEntry(const QString& entryId, QString* err);

}  // namespace outlookcom
