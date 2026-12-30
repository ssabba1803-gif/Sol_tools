#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include <QDir>
#include <QFile>
#include <QMimeDatabase>
#include <QTemporaryDir>

#include "core/OutlookComWinPriv.h"
#include "core/TextUtil.h"

namespace outlookcom {
namespace win {
namespace {

void readAttachments(IDispatch* item, const QString& tmpDir, RawMail* mail) {
  IDispatch* atts = propObj(item, L"Attachments");
  if (!atts) {
    return;
  }
  QMimeDatabase mimeDb;
  const long count = propCount(atts);
  for (long i = 1; i <= count; ++i) {
    IDispatch* a = itemAt(atts, i);
    if (!a) {
      continue;
    }
    QString name = propStr(a, L"FileName");
    if (name.isEmpty()) {
      name = QStringLiteral("attachment_%1.bin").arg(i);
    } else {
      name = textutil::sanitizeFileName(name);
    }
    const QDir dir(tmpDir);
    const QString rootAbs = QDir::cleanPath(dir.absolutePath());
    const QString path = QDir::cleanPath(
        dir.absoluteFilePath(QStringLiteral("a_%1_%2").arg(i).arg(name)));
    const bool inside = path.startsWith(rootAbs + QLatin1Char('/'));
    if (!inside) {
      a->Release();
      continue;
    }
    VARIANT arg;
    arg.vt = VT_BSTR;
    arg.bstrVal = SysAllocString(
        reinterpret_cast<const wchar_t*>(path.utf16()));
    VARIANT res;
    VariantInit(&res);
    DISPID id = 0;
    OLECHAR* fn = const_cast<OLECHAR*>(L"SaveAsFile");
    if (SUCCEEDED(a->GetIDsOfNames(IID_NULL, &fn, 1, LOCALE_USER_DEFAULT,
                                   &id))) {
      DISPPARAMS dp = {&arg, nullptr, 1, 0};
      a->Invoke(id, IID_NULL, LOCALE_USER_DEFAULT,
                DISPATCH_METHOD | DISPATCH_PROPERTYGET, &dp, &res, nullptr,
                nullptr);
    }
    SysFreeString(arg.bstrVal);
    VariantClear(&res);
    QFile f(path);
    if (f.open(QIODevice::ReadOnly)) {
      RawAttachment ra;
      ra.name = name;
      ra.data = f.readAll();
      ra.mime = mimeDb.mimeTypeForFileNameAndData(name, ra.data).name();
      mail->attachments.append(ra);
    }
    a->Release();
  }
  atts->Release();
}

}  // namespace

// Items.Sort("[ReceivedTime]", True): newest first so scans can stop early.
bool sortReceivedDesc(IDispatch* items) {
  if (!items) {
    return false;
  }
  VARIANT args[2];
  VariantInit(&args[0]);
  VariantInit(&args[1]);
  args[0].vt = VT_BOOL;
  args[0].boolVal = VARIANT_TRUE;
  args[1].vt = VT_BSTR;
  args[1].bstrVal = SysAllocString(L"[ReceivedTime]");
  DISPID id = 0;
  OLECHAR* name = const_cast<OLECHAR*>(L"Sort");
  bool ok = false;
  if (SUCCEEDED(items->GetIDsOfNames(IID_NULL, &name, 1, LOCALE_USER_DEFAULT,
                                     &id))) {
    DISPPARAMS dp = {args, nullptr, 2, 0};
    VARIANT res;
    VariantInit(&res);
    ok = SUCCEEDED(items->Invoke(id, IID_NULL, LOCALE_USER_DEFAULT,
                                 DISPATCH_METHOD, &dp, &res, nullptr,
                                 nullptr));
    VariantClear(&res);
  }
  SysFreeString(args[1].bstrVal);
  return ok;
}

QVector<RawMail> readOutlookItem(IDispatch* item, const QString& folder,
                                 const QString& prefix, qint64 sinceMs) {
  QVector<RawMail> out;
  RawMail m;
  m.folder = folder;
  m.entryId = propStr(item, L"EntryID");
  m.sourceKey = prefix + m.entryId;
  VARIANT d;
  if (invokeV(item, L"ReceivedTime", DISPATCH_PROPERTYGET, &d)) {
    m.sentAt = oleDateMs(d);
    VariantClear(&d);
  }
  if (sinceMs > 0 && m.sentAt < sinceMs) {
    return out;
  }
  m.subject = propStr(item, L"Subject");
  m.fromName = propStr(item, L"SenderName");
  m.fromAddr = propStr(item, L"SenderEmailAddress");
  m.bodyHtml = propStr(item, L"HTMLBody");
  m.bodyText = propStr(item, L"Body");
  const QString to = propStr(item, L"To");
  if (!to.isEmpty()) {
    m.to = QStringList{to};
  }
  m.sizeBytes = m.bodyHtml.toUtf8().size();
  QTemporaryDir tmp;
  if (tmp.isValid()) {
    readAttachments(item, tmp.path(), &m);
  }
  out.append(m);
  return out;
}

}  // namespace win
}  // namespace outlookcom
#endif
