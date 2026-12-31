#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include <QThread>

#include "core/OutlookComWinPst.h"
#include "core/OutlookComWinPstRead.h"
#include "core/OutlookComWinPriv.h"
#include "core/PstPath.h"
#include "core/PstTypes.h"

using outlookcom::win::itemAt;
using outlookcom::win::propCount;
using outlookcom::win::propObj;
using outlookcom::win::propStr;

namespace pstimport {

bool pstImportSupported() { return pstbackup::pstSupported(); }

std::unique_ptr<PstReadPort> createReadPort() {
  return std::make_unique<WinPstReadPort>();
}

}  // namespace pstimport

namespace {
IDispatch* findStoreFolder(IDispatch* ns, const QString& pstPath) {
  IDispatch* folders = propObj(ns, L"Folders");
  if (!folders) {
    return nullptr;
  }
  IDispatch* found = nullptr;
  const long count = propCount(folders);
  for (long i = 1; i <= count; ++i) {
    IDispatch* root = itemAt(folders, i);
    if (!root) {
      continue;
    }
    IDispatch* store = propObj(root, L"Store");
    QString filePath;
    if (store) {
      filePath = propStr(store, L"FilePath");
      store->Release();
    }
    const bool same = pstpath::samePstPath(filePath, pstPath);
    if (!same) {
      root->Release();
      continue;
    }
    if (found) {
      found->Release();
    }
    found = root;
  }
  folders->Release();
  return found;
}
}  // namespace

WinPstReadPort::~WinPstReadPort() { releaseAll(); }

bool WinPstReadPort::supported() const { return pstbackup::pstSupported(); }

void WinPstReadPort::releaseAll() {
  for (auto it = m_folders.begin(); it != m_folders.end(); ++it) {
    if (it.value()) {
      it.value()->Release();
    }
  }
  m_folders.clear();
  if (m_ns) {
    m_ns->Release();
    m_ns = nullptr;
  }
  if (m_app) {
    m_app->Release();
    m_app = nullptr;
  }
  if (m_comInit) {
    CoUninitialize();
    m_comInit = false;
  }
}

pstbackup::Error WinPstReadPort::ensureReady() {
  if (!supported()) {
    return pstbackup::makeNotRunningError();
  }
  releaseAll();
  const HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  if (SUCCEEDED(init)) {
    m_comInit = true;
  }
  CLSID clsid;
  if (FAILED(CLSIDFromProgID(L"Outlook.Application", &clsid))) {
    return pstbackup::makeNotRunningError();
  }
  IUnknown* unk = nullptr;
  const HRESULT active = GetActiveObject(clsid, nullptr, &unk);
  if (FAILED(active) || !unk) {
    return pstbackup::makeNotRunningError();
  }
  unk->QueryInterface(IID_IDispatch, reinterpret_cast<void**>(&m_app));
  unk->Release();
  if (!m_app) {
    return pstbackup::makeNotRunningError();
  }
  VARIANT arg;
  VariantInit(&arg);
  arg.vt = VT_BSTR;
  arg.bstrVal = SysAllocString(L"MAPI");
  VARIANT out;
  const outlookcom::win::pst::ComCall r =
      outlookcom::win::pst::invokeNamed(
          m_app, L"GetNamespace", DISPATCH_METHOD | DISPATCH_PROPERTYGET,
          &arg, 1, &out);
  SysFreeString(arg.bstrVal);
  if (r.hr == S_OK) {
    m_ns = outlookcom::win::pst::takeDisp(&out);
  } else {
    VariantClear(&out);
  }
  if (!m_ns) {
    return pstbackup::makeError(
        pstbackup::ErrorCode::IoError,
        QStringLiteral("Outlook 세션에 연결하지 못했습니다"),
        QStringLiteral("Classic Outlook이 응답하지 않거나 프로필이 열려 "
                       "있지 않습니다."),
        QStringLiteral("Classic Outlook을 다시 실행한 뒤 시도하세요."));
  }
  return pstbackup::Error();
}

#endif
