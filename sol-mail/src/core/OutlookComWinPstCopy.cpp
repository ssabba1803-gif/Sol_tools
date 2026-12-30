#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include "core/OutlookComWinPst.h"
#include "core/OutlookComWinPriv.h"
#include "core/PstTypes.h"

pstbackup::Error WinPstPort::copyMail(const pstbackup::MailRef& mail,
                                      const QString& folderId) {
  IDispatch* dest = m_folders.value(folderId);
  if (!dest || !m_ns) {
    return pstbackup::makeIoError(
        QStringLiteral("PST 대상 폴더가 없습니다."));
  }
  using namespace outlookcom::win::pst;
  VARIANT args[2];
  VariantInit(&args[0]);
  VariantInit(&args[1]);
  args[0].vt = VT_BSTR;
  args[0].bstrVal = SysAllocString(
      reinterpret_cast<const wchar_t*>(mail.entryId.utf16()));
  args[1].vt = VT_BSTR;
  args[1].bstrVal = SysAllocString(
      reinterpret_cast<const wchar_t*>(mail.sourceStoreId.utf16()));
  const int argc = mail.sourceStoreId.isEmpty() ? 1 : 2;
  VARIANT out;
  ComCall r = invokeNamed(m_ns, L"GetItemFromID",
                          DISPATCH_METHOD | DISPATCH_PROPERTYGET, args, argc,
                          &out);
  SysFreeString(args[0].bstrVal);
  SysFreeString(args[1].bstrVal);
  if (FAILED(r.hr)) {
    VariantClear(&out);
    return mapComFailure(r.hr, r.description, false);
  }
  IDispatch* item = takeDisp(&out);
  if (!item) {
    return pstbackup::makeError(
        pstbackup::ErrorCode::IoError,
        QStringLiteral("원본 메일을 찾지 못했습니다"),
        QStringLiteral("Outlook에서 메일(EntryID)을 다시 열지 못했습니다. "
                       "메일이 이동되었거나 삭제되었을 수 있습니다."),
        QStringLiteral("Outlook 동기화가 끝난 뒤 다시 시도하세요. 나머지 "
                       "메일은 계속 복사됩니다."));
  }
  VARIANT copyOut;
  r = invokeNone(item, L"Copy",
                 DISPATCH_METHOD | DISPATCH_PROPERTYGET, &copyOut);
  item->Release();
  if (FAILED(r.hr)) {
    VariantClear(&copyOut);
    return mapComFailure(r.hr, r.description, false);
  }
  IDispatch* copied = takeDisp(&copyOut);
  if (!copied) {
    return pstbackup::makeIoError(
        QStringLiteral("메일 복사본을 만들지 못했습니다."));
  }
  VARIANT moveArg;
  VariantInit(&moveArg);
  moveArg.vt = VT_DISPATCH;
  moveArg.pdispVal = dest;
  VARIANT moveOut;
  r = invokeNamed(copied, L"Move",
                  DISPATCH_METHOD | DISPATCH_PROPERTYGET, &moveArg, 1,
                  &moveOut);
  if (FAILED(r.hr)) {
    VARIANT delOut;
    invokeNone(copied, L"Delete", DISPATCH_METHOD, &delOut);
    VariantClear(&delOut);
    copied->Release();
    VariantClear(&moveOut);
    return mapComFailure(r.hr, r.description, false);
  }
  VariantClear(&moveOut);
  copied->Release();
  return pstbackup::Error();
}

#endif
