#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include "core/OutlookComWinPriv.h"

namespace outlookcom {
namespace win {

namespace {

HRESULT getDispId(IDispatch* obj, const wchar_t* name, DISPID* id) {
  OLECHAR* n = const_cast<OLECHAR*>(name);
  return obj->GetIDsOfNames(IID_NULL, &n, 1, LOCALE_USER_DEFAULT, id);
}

IDispatch* takeDispatch(VARIANT* v) {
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

}  // namespace

IDispatch* acquireApp(const CLSID& clsid) {
  IDispatch* app = nullptr;
  IUnknown* unk = nullptr;
  const HRESULT act = GetActiveObject(clsid, nullptr, &unk);
  if (SUCCEEDED(act) && unk) {
    unk->QueryInterface(IID_IDispatch, reinterpret_cast<void**>(&app));
    unk->Release();
  }
  if (!app) {
    CoCreateInstance(clsid, nullptr, CLSCTX_LOCAL_SERVER, IID_IDispatch,
                     reinterpret_cast<void**>(&app));
  }
  return app;
}

bool invokeV(IDispatch* obj, const wchar_t* name, WORD flags, VARIANT* out) {
  if (out) {
    VariantInit(out);
  }
  if (!obj) {
    return false;
  }
  DISPID id = 0;
  if (FAILED(getDispId(obj, name, &id))) {
    return false;
  }
  DISPPARAMS dp = {nullptr, nullptr, 0, 0};
  return SUCCEEDED(obj->Invoke(id, IID_NULL, LOCALE_USER_DEFAULT, flags, &dp,
                               out, nullptr, nullptr));
}

bool invoke1(IDispatch* obj, const wchar_t* name, VARIANT arg, VARIANT* out) {
  if (out) {
    VariantInit(out);
  }
  if (!obj) {
    return false;
  }
  DISPID id = 0;
  if (FAILED(getDispId(obj, name, &id))) {
    return false;
  }
  DISPPARAMS dp = {&arg, nullptr, 1, 0};
  return SUCCEEDED(obj->Invoke(id, IID_NULL, LOCALE_USER_DEFAULT,
                               DISPATCH_PROPERTYGET | DISPATCH_METHOD, &dp,
                               out, nullptr, nullptr));
}

QString propStr(IDispatch* o, const wchar_t* n) {
  VARIANT v;
  if (!invokeV(o, n, DISPATCH_PROPERTYGET, &v)) {
    return QString();
  }
  QString s;
  if (v.vt == VT_BSTR && v.bstrVal) {
    s = QString::fromWCharArray(v.bstrVal, SysStringLen(v.bstrVal));
  }
  VariantClear(&v);
  return s;
}

IDispatch* propObj(IDispatch* o, const wchar_t* n) {
  VARIANT v;
  if (!invokeV(o, n, DISPATCH_PROPERTYGET | DISPATCH_METHOD, &v)) {
    return nullptr;
  }
  return takeDispatch(&v);
}

IDispatch* itemAt(IDispatch* items, long idx) {
  VARIANT arg;
  arg.vt = VT_I4;
  arg.lVal = idx;
  VARIANT v;
  if (!invoke1(items, L"Item", arg, &v)) {
    return nullptr;
  }
  return takeDispatch(&v);
}

IDispatch* defaultFolder(IDispatch* ns, long folderId) {
  VARIANT arg;
  arg.vt = VT_I4;
  arg.lVal = folderId;
  VARIANT v;
  if (!invoke1(ns, L"GetDefaultFolder", arg, &v)) {
    return nullptr;
  }
  return takeDispatch(&v);
}

// Reads a COM collection's Count property. Returns false when the query
// failed or did not yield an integer, so callers never mistake a failed
// lookup for a real count of 0.
bool propCount(IDispatch* o, long* out) {
  if (out) {
    *out = 0;
  }
  VARIANT v;
  if (!invokeV(o, L"Count", DISPATCH_PROPERTYGET, &v)) {
    return false;
  }
  const bool ok = v.vt == VT_I4;
  const long r = ok ? v.lVal : 0;
  VariantClear(&v);
  if (ok && out) {
    *out = r;
  }
  return ok;
}

}  // namespace win
}  // namespace outlookcom
#endif
