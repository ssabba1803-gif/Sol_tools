#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include <QThread>

#include "core/OutlookComWinPst.h"
#include "core/OutlookComWinPstRead.h"
#include "core/OutlookComWinPriv.h"
#include "core/PstPath.h"
#include "core/PstTypes.h"

using outlookcom::win::propObj;
using outlookcom::win::propStr;

namespace {

IDispatch* storeFolder(IDispatch* ns, const QString& pstPath) {
  IDispatch* folders = propObj(ns, L"Folders");
  if (!folders) {
    return nullptr;
  }
  long count = 0;
  if (!outlookcom::win::propCount(folders, &count)) {
    folders->Release();
    return nullptr;
  }
  IDispatch* found = nullptr;
  for (long i = 1; i <= count; ++i) {
    IDispatch* root = outlookcom::win::itemAt(folders, i);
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

// StoreID of the store that owns `folder` (Store.StoreID, falling back to the
// folder's own StoreID). GetItemFromID needs it to find items in a mounted
// PST rather than only in the default store.
QString storeIdOfFolder(IDispatch* folder) {
  IDispatch* store = propObj(folder, L"Store");
  QString id;
  if (store) {
    id = propStr(store, L"StoreID");
    store->Release();
  }
  if (id.trimmed().isEmpty()) {
    id = propStr(folder, L"StoreID");
  }
  return id.trimmed();
}

}  // namespace

pstbackup::Error WinPstReadPort::addStore(const QString& pstPath) {
  VARIANT arg;
  VariantInit(&arg);
  arg.vt = VT_BSTR;
  arg.bstrVal = SysAllocString(
      reinterpret_cast<const wchar_t*>(pstPath.utf16()));
  VARIANT out;
  outlookcom::win::pst::ComCall r =
      outlookcom::win::pst::invokeNamed(m_ns, L"AddStore", DISPATCH_METHOD,
                                        &arg, 1, &out);
  SysFreeString(arg.bstrVal);
  VariantClear(&out);
  if (r.hr == S_OK) {
    return pstbackup::Error();
  }
  return outlookcom::win::pst::mapComFailure(r.hr, r.description, true);
}

pstbackup::Error WinPstReadPort::openStore(const QString& pstPath,
                                           QString* storeId) {
  if (!m_ns) {
    return pstbackup::makeNotRunningError();
  }
  IDispatch* root = storeFolder(m_ns, pstPath);
  const pstbackup::Error mounted =
      root ? pstbackup::Error() : addStore(pstPath);
  if (!mounted.ok()) {
    return mounted;
  }
  for (int i = 0; !root && i < 20; ++i) {
    QThread::msleep(100);
    root = storeFolder(m_ns, pstPath);
  }
  if (!root) {
    return pstbackup::makeError(
        pstbackup::ErrorCode::IoError,
        QStringLiteral("PST 폴더를 열지 못했습니다"),
        QStringLiteral("Outlook이 .pst 파일을 추가했지만 폴더를 열지 "
                       "못했습니다."),
        QStringLiteral("Outlook을 다시 시작한 뒤 같은 .pst를 다시 "
                       "선택하세요."));
  }
  const QString realStoreId = storeIdOfFolder(root);
  if (realStoreId.isEmpty()) {
    root->Release();
    return pstbackup::makeError(
        pstbackup::ErrorCode::IoError,
        QStringLiteral("PST 저장소 ID를 확인하지 못했습니다"),
        QStringLiteral("Outlook이 .pst 저장소의 StoreID를 돌려주지 않아 "
                       "메일을 찾을 수 없습니다."),
        QStringLiteral("Classic Outlook을 다시 시작한 뒤 같은 .pst를 다시 "
                       "선택하세요."));
  }
  m_storeId = realStoreId;
  m_folders.insert(QString(), root);
  if (storeId) {
    *storeId = m_storeId;
  }
  return pstbackup::Error();
}

void WinPstReadPort::closeStore(const QString& storeId) {
  Q_UNUSED(storeId);
  IDispatch* root = m_folders.value(QString());
  if (root && m_ns) {
    VARIANT arg;
    VariantInit(&arg);
    arg.vt = VT_DISPATCH;
    arg.pdispVal = root;
    VARIANT out;
    VariantInit(&out);
    outlookcom::win::pst::invokeNamed(m_ns, L"RemoveStore", DISPATCH_METHOD,
                                      &arg, 1, &out);
    VariantClear(&out);
  }
  releaseAll();
}

#endif
