#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include <QProcess>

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

void collectFolder(IDispatch* folder, const QString& name, qint64 sinceMs,
                   const ProgressCallback& progress, QVector<RawMail>* out) {
  if (!folder) { return; }
  IDispatch* items = win::propObj(folder, L"Items");
  if (!items) { return; }
  // Most recent first: an incremental sync can stop at the first old mail
  // and a first sync can stop after the latest N mails.
  const bool sorted = win::sortReceivedDesc(items);
  const long total = win::propCount(items);
  const long cap = outlookFolderLimit(sinceMs, int(total));
  for (long i = 1; i <= cap; ++i) {
    IDispatch* it = win::itemAt(items, i);
    if (!it) {
      continue;
    }
    const QVector<RawMail> got = win::readOutlookItem(
        it, name, QStringLiteral("outlook:"), sinceMs);
    it->Release();
    if (got.isEmpty() && sinceMs > 0 && sorted) {
      break;
    }
    if (got.isEmpty()) {
      continue;
    }
    for (const RawMail& m : got) {
      out->append(m);
    }
    const bool tick = i == cap || (i % 5) == 0;
    if (progress && tick) {
      progress(outlookProgressText(name, int(i), int(cap)));
    }
  }
  if (progress) {
    progress(outlookProgressText(name, int(cap), int(cap)));
  }
  items->Release();
}

}  // namespace

bool available() {
  CLSID clsid;
  return SUCCEEDED(CLSIDFromProgID(L"Outlook.Application", &clsid));
}

bool test(QString* err) {
  const HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  CLSID clsid;
  if (FAILED(CLSIDFromProgID(L"Outlook.Application", &clsid))) {
    setErrText(err, QStringLiteral("Classic Outlook이 설치되어 있지 않습니다."));
    uninitCom(init);
    return false;
  }
  IDispatch* app = win::acquireApp(clsid);
  const bool ok = app != nullptr;
  releaseDispatch(app);
  uninitCom(init);
  if (!ok) {
    setErrText(err,
               QStringLiteral("실행 중인 Outlook 세션에 연결하지 못했습니다."));
    return false;
  }
  if (err) {
    err->clear();
  }
  return true;
}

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
  if (ns && policy.inbox) {
    IDispatch* inbox = win::defaultFolder(ns, 6);
    collectFolder(inbox, QStringLiteral("INBOX"), sinceMs, progress, &out);
    releaseDispatch(inbox);
  }
  if (ns && policy.sent) {
    IDispatch* sent = win::defaultFolder(ns, 5);
    collectFolder(sent, QStringLiteral("Sent"), sinceMs, progress, &out);
    releaseDispatch(sent);
  }
  releaseDispatch(ns);
  releaseDispatch(app);
  uninitCom(init);
  return out;
}

bool openEntry(const QString& entryId, QString* err) {
  const bool ok = QProcess::startDetached(
      QStringLiteral("outlook.exe"),
      {QStringLiteral("/select"), entryId});
  if (!ok) {
    setErrText(err, QStringLiteral("Outlook을 실행하지 못했습니다."));
  }
  return ok;
}

}  // namespace outlookcom
#endif
