#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include <QDir>
#include <QFileInfo>

#include "core/OutlookComWinPst.h"
#include "core/OutlookComWinPriv.h"
#include "core/PstTypes.h"

using outlookcom::win::itemAt;
using outlookcom::win::propCount;
using outlookcom::win::propObj;
using outlookcom::win::propStr;

pstbackup::Error WinPstPort::ensureReady() {
  if (!supported()) {
    return pstbackup::makeNotRunningError();
  }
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
        QStringLiteral("Classic Outlook이 응답하지 않거나 프로필이 "
                       "열려 있지 않습니다."),
        QStringLiteral("Outlook 창을 닫았다가 Classic Outlook을 다시 "
                       "실행한 뒤 시도하세요."));
  }
  return pstbackup::Error();
}

IDispatch* WinPstPort::findStoreRoot(const QString& pstPath) const {
  if (!m_ns) {
    return nullptr;
  }
  const QString target =
      QDir::cleanPath(QFileInfo(pstPath).absoluteFilePath());
  IDispatch* folders = propObj(m_ns, L"Folders");
  if (!folders) {
    return nullptr;
  }
  const long count = propCount(folders);
  IDispatch* found = nullptr;
  for (long i = 1; i <= count; ++i) {
    IDispatch* root = itemAt(folders, i);
    if (!root) {
      continue;
    }
    IDispatch* store = propObj(root, L"Store");
    QString fp;
    if (store) {
      fp = propStr(store, L"FilePath");
      store->Release();
    }
    const QString norm = QDir::cleanPath(QFileInfo(fp).absoluteFilePath());
    const bool same =
        !fp.isEmpty() && norm.compare(target, Qt::CaseInsensitive) == 0;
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

IDispatch* WinPstPort::findSubfolder(IDispatch* root,
                                     const QString& name) const {
  if (!root) {
    return nullptr;
  }
  IDispatch* folders = propObj(root, L"Folders");
  if (!folders) {
    return nullptr;
  }
  const long count = propCount(folders);
  IDispatch* found = nullptr;
  for (long i = 1; i <= count; ++i) {
    IDispatch* f = itemAt(folders, i);
    if (!f) {
      continue;
    }
    const QString n = propStr(f, L"Name");
    if (n.compare(name, Qt::CaseInsensitive) != 0) {
      f->Release();
      continue;
    }
    if (found) {
      found->Release();
    }
    found = f;
  }
  folders->Release();
  return found;
}

#endif
