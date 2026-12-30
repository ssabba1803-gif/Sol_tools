#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include "core/OutlookComWinPst.h"
#include "core/OutlookComWinPriv.h"
#include "core/PstTypes.h"

namespace outlookcom {
namespace win {
namespace pst {

QString readMessageId(IDispatch* item) {
  if (!item) {
    return QString();
  }
  IDispatch* pa = propObj(item, L"PropertyAccessor");
  if (!pa) {
    return QString();
  }
  const wchar_t* tags[2] = {
      L"http://schemas.microsoft.com/mapi/proptag/0x1035001F",
      L"http://schemas.microsoft.com/mapi/proptag/0x1035001E"};
  QString id;
  for (int i = 0; i < 2; ++i) {
    VARIANT arg;
    VariantInit(&arg);
    arg.vt = VT_BSTR;
    arg.bstrVal = SysAllocString(tags[i]);
    VARIANT out;
    const ComCall r = invokeNamed(pa, L"GetProperty",
                                  DISPATCH_METHOD | DISPATCH_PROPERTYGET,
                                  &arg, 1, &out);
    SysFreeString(arg.bstrVal);
    QString got;
    if (r.hr == S_OK && out.vt == VT_BSTR && out.bstrVal) {
      got = QString::fromWCharArray(out.bstrVal, SysStringLen(out.bstrVal));
    }
    VariantClear(&out);
    if (!got.isEmpty()) {
      id = got;
      break;
    }
  }
  pa->Release();
  return id.trimmed();
}

pstbackup::Error addStoreEx(IDispatch* ns, const QString& pstPath) {
  VARIANT args[2];
  VariantInit(&args[0]);
  VariantInit(&args[1]);
  args[0].vt = VT_BSTR;
  args[0].bstrVal = SysAllocString(
      reinterpret_cast<const wchar_t*>(pstPath.utf16()));
  args[1].vt = VT_I4;
  args[1].lVal = 3;  // olStoreUnicode
  VARIANT out;
  const ComCall r = invokeNamed(ns, L"AddStoreEx", DISPATCH_METHOD,
                                args, 2, &out);
  SysFreeString(args[0].bstrVal);
  VariantClear(&out);
  if (r.hr != S_OK) {
    return mapComFailure(r.hr, r.description, true);
  }
  return pstbackup::Error();
}

pstbackup::Error mapComFailure(HRESULT hr, const QString& desc,
                               bool addStore) {
  const unsigned long code = static_cast<unsigned long>(hr);
  const bool disk = code == 0x80070070UL || code == 0x80070027UL ||
                    code == 0x80070039UL;
  if (disk) {
    return pstbackup::makeDiskFullError(-1, -1);
  }
  QString detail = desc.trimmed();
  if (detail.size() > 120) {
    detail = detail.left(120) + QStringLiteral("…");
  }
  const QString lower = detail.toLower();
  const bool policy = code == 0x80070005UL || code == 0x80030005UL ||
                      lower.contains(QStringLiteral("policy")) ||
                      lower.contains(QStringLiteral("정책")) ||
                      lower.contains(QStringLiteral("blocked")) ||
                      lower.contains(QStringLiteral("access")) ||
                      lower.contains(QStringLiteral("denied"));
  if (policy || addStore) {
    return pstbackup::makePolicyError(detail);
  }
  const QString cause =
      detail.isEmpty()
          ? QStringLiteral("Outlook이 요청을 거부했습니다 (HRESULT %1).")
                .arg(code, 8, 16, QLatin1Char('0'))
          : detail;
  return pstbackup::makeError(
      pstbackup::ErrorCode::Unknown,
      QStringLiteral("Outlook 작업이 실패했습니다"), cause,
      QStringLiteral("Classic Outlook을 다시 실행한 뒤 재시도하세요. 이미 "
                     "복사된 메일은 건너뛰므로 이어서 진행됩니다."));
}

}  // namespace pst
}  // namespace win
}  // namespace outlookcom
#endif
