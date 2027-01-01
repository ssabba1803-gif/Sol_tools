#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include "core/ErrorUtil.h"
#include "core/OutlookCom.h"
#include "core/OutlookComWinPriv.h"
#include "core/OutlookFetchPolicy.h"

namespace outlookcom {
namespace {

void releaseDispatch(IDispatch* p) {
  if (p) { p->Release(); }
}

void uninitCom(HRESULT init) {
  if (SUCCEEDED(init)) { CoUninitialize(); }
}

}  // namespace

QVector<RawMail> fetch(qint64 sinceMs, const FolderPolicy& policy,
                       QString* err, ProgressCallback progress) {
  QVector<RawMail> out;
  const HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  CLSID clsid;
  if (FAILED(CLSIDFromProgID(L"Outlook.Application", &clsid))) {
    setErrText(err, QStringLiteral("Classic Outlook이 설치되어 있지 않습니다."));
    uninitCom(init);
    return out;
  }
  IDispatch* app = win::acquireApp(clsid);
  if (!app) {
    setErrText(err,
               QStringLiteral("실행 중인 Outlook 세션에 연결하지 못했습니다."));
    uninitCom(init);
    return out;
  }
  VARIANT arg;
  VariantInit(&arg);
  arg.vt = VT_BSTR;
  arg.bstrVal = SysAllocString(L"MAPI");
  VARIANT nsv;
  VariantInit(&nsv);
  IDispatch* ns = nullptr;
  if (win::invoke1(app, L"GetNamespace", arg, &nsv) &&
      nsv.vt == VT_DISPATCH && nsv.pdispVal) {
    ns = nsv.pdispVal;
    ns->AddRef();
  }
  VariantClear(&nsv);
  SysFreeString(arg.bstrVal);
  if (!ns) {
    setErrText(err,
               QStringLiteral("Outlook 네임스페이스에 연결하지 못했습니다."));
    releaseDispatch(app);
    uninitCom(init);
    return out;
  }
  if (policy.inbox) {
    IDispatch* inbox = win::defaultFolder(ns, 6);
    win::collectFolder(inbox, QStringLiteral("INBOX"), sinceMs, progress,
                       &out, err);
    releaseDispatch(inbox);
  }
  if (policy.sent) {
    IDispatch* sent = win::defaultFolder(ns, 5);
    win::collectFolder(sent, QStringLiteral("Sent"), sinceMs, progress, &out,
                       err);
    releaseDispatch(sent);
  }
  // olFolderDeletedItems = 3 (지운편지함) — readable, never deleted by us.
  if (policy.deleted) {
    IDispatch* trash = win::defaultFolder(ns, 3);
    win::collectFolder(trash, QStringLiteral("Deleted"), sinceMs, progress,
                       &out, err);
    releaseDispatch(trash);
  }
  releaseDispatch(ns);
  releaseDispatch(app);
  uninitCom(init);
  return out;
}

}  // namespace outlookcom
#endif
