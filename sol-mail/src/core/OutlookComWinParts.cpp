#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include <QDir>
#include <QFile>
#include <QMimeDatabase>
#include <QTemporaryDir>

#include "core/ErrorUtil.h"
#include "core/OutlookComWinPst.h"
#include "core/OutlookComWinPriv.h"
#include "core/TextUtil.h"

namespace outlookcom {
namespace win {
namespace {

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
                                 const QString& prefix, qint64 sinceMs,
                                 QString* err) {
  QVector<RawMail> out;
  RawMail m;
  m.folder = folder;
  m.entryId = propStr(item, L"EntryID");
  if (m.entryId.isEmpty()) {
    setErrText(err, QStringLiteral("메일 식별자(EntryID)를 읽지 못했습니다."));
    return out;
  }
  m.sourceKey = prefix + m.entryId;
  VARIANT d;
  if (!invokeV(item, L"ReceivedTime", DISPATCH_PROPERTYGET, &d)) {
    setErrText(err, QStringLiteral("메일의 받은시각을 읽지 못했습니다."));
    return out;
  }
  m.sentAt = oleDateMs(d);
  VariantClear(&d);
  if (sinceMs > 0 && m.sentAt <= 0) {
    setErrText(err, QStringLiteral("메일의 받은시각을 확인하지 못했습니다."));
    return out;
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
  if (!tmp.isValid()) {
    setErrText(err, QStringLiteral(
                         "첨부를 저장할 임시 폴더를 만들지 못했습니다."));
    return out;
  }
  const pstbackup::Error ae = readAttachments(item, tmp.path(), &m);
  if (!ae.ok()) {
    setErrText(err, ae.text());
    return out;
  }
  out.append(m);
  return out;
}

}  // namespace win
}  // namespace outlookcom
#endif
