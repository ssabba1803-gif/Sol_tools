#pragma once

#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include <QString>
#include <QVector>

#include "core/MailSource.h"
#include "core/PstTypes.h"

namespace outlookcom {
namespace win {

bool invokeV(IDispatch* obj, const wchar_t* name, WORD flags, VARIANT* out);
bool invoke1(IDispatch* obj, const wchar_t* name, VARIANT arg, VARIANT* out);
QString propStr(IDispatch* o, const wchar_t* n);
IDispatch* propObj(IDispatch* o, const wchar_t* n);
IDispatch* itemAt(IDispatch* items, long idx);
IDispatch* defaultFolder(IDispatch* ns, long folderId);
qint64 oleDateMs(const VARIANT& v);
// Returns false when Count could not be read (never 0 for a failed query).
bool propCount(IDispatch* o, long* out);
bool sortReceivedDesc(IDispatch* items);
IDispatch* acquireApp(const CLSID& clsid);
QVector<RawMail> readOutlookItem(IDispatch* item, const QString& folder,
                                 const QString& prefix, qint64 sinceMs,
                                 QString* err);
// Reads one item's attachments into mail->attachments (shared by the sync and
// PST-import readers). Returns an error when the attachment count cannot be
// queried, so the mail is not stored as if it had no attachments.
pstbackup::Error readAttachments(IDispatch* item, const QString& tmpDir,
                                 RawMail* mail);
// Collects one default folder's mails. Folder/item enumeration and read
// problems are accumulated into err instead of being dropped silently.
void collectFolder(IDispatch* folder, const QString& name, qint64 sinceMs,
                   const ProgressCallback& progress, QVector<RawMail>* out,
                   QString* err);

}  // namespace win
}  // namespace outlookcom
#endif
