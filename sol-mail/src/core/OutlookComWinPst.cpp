#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include <cstring>
#include <vector>

#include "core/OutlookComWinPst.h"
#include "core/OutlookComWinPriv.h"
#include "core/PstTypes.h"

namespace pstbackup {

bool pstSupported() {
  CLSID clsid;
  return SUCCEEDED(CLSIDFromProgID(L"Outlook.Application", &clsid));
}

std::unique_ptr<PstPort> createPort() {
  return std::make_unique<WinPstPort>();
}

}  // namespace pstbackup

namespace outlookcom {
namespace win {
namespace pst {

ComCall invokeNamed(IDispatch* obj, const wchar_t* name, WORD flags,
                    VARIANT* args, int argc, VARIANT* out) {
  ComCall r;
  if (out) {
    VariantInit(out);
  }
  if (!obj) {
    return r;
  }
  DISPID id = 0;
  OLECHAR* n = const_cast<OLECHAR*>(name);
  if (FAILED(obj->GetIDsOfNames(IID_NULL, &n, 1, LOCALE_USER_DEFAULT, &id))) {
    r.description = QStringLiteral("Outlook COM 이름 조회 실패");
    return r;
  }
  const int count = argc > 0 ? argc : 0;
  std::vector<VARIANT> rev(static_cast<size_t>(count));
  for (int i = 0; i < count; ++i) {
    rev[static_cast<size_t>(i)] = args[count - 1 - i];
  }
  DISPPARAMS dp;
  dp.rgvarg = rev.empty() ? nullptr : rev.data();
  dp.rgdispidNamedArgs = nullptr;
  dp.cArgs = static_cast<UINT>(count);
  dp.cNamedArgs = 0;
  EXCEPINFO ex;
  std::memset(&ex, 0, sizeof(ex));
  r.hr = obj->Invoke(id, IID_NULL, LOCALE_USER_DEFAULT, flags, &dp, out,
                     &ex, nullptr);
  if (ex.bstrDescription) {
    r.description = QString::fromWCharArray(ex.bstrDescription);
  }
  if (r.hr == DISP_E_EXCEPTION && FAILED(ex.scode)) {
    r.hr = ex.scode;
  }
  SysFreeString(ex.bstrSource);
  SysFreeString(ex.bstrDescription);
  SysFreeString(ex.bstrHelpFile);
  return r;
}

ComCall invokeNone(IDispatch* obj, const wchar_t* name, WORD flags,
                   VARIANT* out) {
  return invokeNamed(obj, name, flags, nullptr, 0, out);
}

IDispatch* takeDisp(VARIANT* v) {
  IDispatch* d = nullptr;
  if (v->vt == VT_DISPATCH) {
    d = v->pdispVal;
  }
  if (d) {
    d->AddRef();
  }
  VariantClear(v);
  return d;
}

long propLong(IDispatch* o, const wchar_t* n) {
  if (!o) {
    return 0;
  }
  VARIANT v;
  if (!invokeV(o, n, DISPATCH_PROPERTYGET, &v)) {
    return 0;
  }
  long r = 0;
  if (v.vt == VT_I4) {
    r = v.lVal;
  }
  if (v.vt == VT_UI4) {
    r = static_cast<long>(v.ulVal);
  }
  VariantClear(&v);
  return r;
}

}  // namespace pst
}  // namespace win
}  // namespace outlookcom

WinPstPort::~WinPstPort() { releaseAll(); }

bool WinPstPort::supported() const { return pstbackup::pstSupported(); }

void WinPstPort::releaseAll() {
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

#endif
