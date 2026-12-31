#pragma once

#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include <QString>
#include <QVector>

#include "core/MailSource.h"

namespace outlookcom {
namespace win {

bool invokeV(IDispatch* obj, const wchar_t* name, WORD flags, VARIANT* out);
bool invoke1(IDispatch* obj, const wchar_t* name, VARIANT arg, VARIANT* out);
QString propStr(IDispatch* o, const wchar_t* n);
IDispatch* propObj(IDispatch* o, const wchar_t* n);
IDispatch* itemAt(IDispatch* items, long idx);
IDispatch* defaultFolder(IDispatch* ns, long folderId);
qint64 oleDateMs(const VARIANT& v);
long propCount(IDispatch* o);
bool sortReceivedDesc(IDispatch* items);
IDispatch* acquireApp(const CLSID& clsid);
QVector<RawMail> readOutlookItem(IDispatch* item, const QString& folder,
                                 const QString& prefix, qint64 sinceMs);
// Reads one item's attachments into mail->attachments (shared by the sync and
// PST-import readers).
void readAttachments(IDispatch* item, const QString& tmpDir, RawMail* mail);

}  // namespace win
}  // namespace outlookcom
#endif
