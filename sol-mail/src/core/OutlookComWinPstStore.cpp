#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include <QFileInfo>
#include <QThread>

#include "core/OutlookComWinPst.h"
#include "core/OutlookComWinPriv.h"
#include "core/PstTypes.h"

using outlookcom::win::propObj;

IDispatch* WinPstPort::ensureSubfolder(IDispatch* root, const QString& name,
                                       pstbackup::Error* err) {
  IDispatch* sub = findSubfolder(root, name);
  if (sub) {
    return sub;
  }
  IDispatch* folders = propObj(root, L"Folders");
  if (!folders) {
    *err = pstbackup::makeIoError(
        QStringLiteral("PST 폴더 목록을 열지 못했습니다."));
    return nullptr;
  }
  VARIANT arg;
  VariantInit(&arg);
  arg.vt = VT_BSTR;
  arg.bstrVal = SysAllocString(
      reinterpret_cast<const wchar_t*>(name.utf16()));
  VARIANT out;
  const outlookcom::win::pst::ComCall r =
      outlookcom::win::pst::invokeNamed(folders, L"Add", DISPATCH_METHOD,
                                        &arg, 1, &out);
  SysFreeString(arg.bstrVal);
  if (r.hr != S_OK) {
    VariantClear(&out);
    folders->Release();
    *err = outlookcom::win::pst::mapComFailure(r.hr, r.description, true);
    return nullptr;
  }
  sub = outlookcom::win::pst::takeDisp(&out);
  folders->Release();
  if (!sub) {
    *err = pstbackup::makeIoError(
        QStringLiteral("PST 하위 폴더를 만들지 못했습니다."));
  }
  return sub;
}

pstbackup::Error WinPstPort::openStore(const QString& pstPath,
                                       QString* storeId) {
  if (!m_ns) {
    return pstbackup::makeNotRunningError();
  }
  IDispatch* root = findStoreRoot(pstPath);
  const bool mounted = root != nullptr;
  const bool existed = QFileInfo::exists(pstPath);
  m_createdStore = false;
  pstbackup::Error addErr;
  if (!mounted) {
    addErr = outlookcom::win::pst::addStoreEx(m_ns, pstPath);
  }
  if (!addErr.ok()) {
    return addErr;
  }
  if (!mounted) {
    root = nullptr;
    for (int i = 0; !root && i < 10; ++i) {
      QThread::msleep(100);
      root = findStoreRoot(pstPath);
    }
  }
  if (!root) {
    return pstbackup::makeError(
        pstbackup::ErrorCode::IoError,
        QStringLiteral("PST 폴더를 찾지 못했습니다"),
        QStringLiteral("Outlook에 PST 파일은 추가했지만 폴더를 열지 "
                       "못했습니다."),
        QStringLiteral("Outlook을 다시 시작한 뒤 같은 .pst 경로로 "
                       "다시 시도하세요."));
  }
  IDispatch* old = m_folders.value(QStringLiteral("root"));
  if (old) {
    old->Release();
  }
  m_folders.insert(QStringLiteral("root"), root);
  // Not mounted yet and the file was missing before AddStoreEx: Outlook
  // just created a fresh empty PST, so an old sidecar journal is stale.
  m_createdStore = !mounted && !existed;
  if (storeId) {
    *storeId = QStringLiteral("root");
  }
  return pstbackup::Error();
}

pstbackup::Error WinPstPort::ensureFolder(const QString& storeId,
                                          const QString& name,
                                          QString* folderId) {
  IDispatch* root = m_folders.value(storeId);
  if (!root) {
    return pstbackup::makeIoError(
        QStringLiteral("PST 저장소가 열려 있지 않습니다."));
  }
  pstbackup::Error err;
  IDispatch* sub = ensureSubfolder(root, name, &err);
  if (!err.ok()) {
    return err;
  }
  const QString token = QStringLiteral("f:") + name;
  IDispatch* old = m_folders.value(token);
  if (old) {
    old->Release();
  }
  m_folders.insert(token, sub);
  if (folderId) {
    *folderId = token;
  }
  return pstbackup::Error();
}

void WinPstPort::closeStore(const QString& storeId, bool keepMounted) {
  IDispatch* root = m_folders.value(storeId);
  if (!keepMounted && root && m_ns) {
    VARIANT arg;
    VariantInit(&arg);
    arg.vt = VT_DISPATCH;
    arg.pdispVal = root;
    VARIANT out;
    outlookcom::win::pst::invokeNamed(m_ns, L"RemoveStore", DISPATCH_METHOD,
                                      &arg, 1, &out);
    VariantClear(&out);
  }
  releaseAll();
}

#endif
