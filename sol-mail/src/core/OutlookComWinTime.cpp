#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <ole2.h>
#include <oleauto.h>

#include "core/OutlookComWinPriv.h"

namespace outlookcom {
namespace win {

// Outlook 개체 모델은 날짜/시간을 로컬 시각의 OLE DATE(VT_DATE)로 돌려준다
// (MAPI에는 UTC로 저장). 로컬 시각을 그대로 UTC로 읽으면 한국에서는 9시간
// 밀리므로, 로컬 SYSTEMTIME으로 바꾼 뒤 UTC로 변환해 epoch ms를 만든다.
qint64 oleDateMs(const VARIANT& v) {
  if (v.vt != VT_DATE) {
    return 0;
  }
  SYSTEMTIME local{};
  if (!VariantTimeToSystemTime(v.date, &local)) {
    return 0;
  }
  SYSTEMTIME utc{};
  if (!TzSpecificLocalTimeToSystemTime(nullptr, &local, &utc)) {
    utc = local;
  }
  FILETIME ft{};
  if (!SystemTimeToFileTime(&utc, &ft)) {
    return 0;
  }
  ULARGE_INTEGER t;
  t.LowPart = ft.dwLowDateTime;
  t.HighPart = ft.dwHighDateTime;
  const ULONGLONG kEpoch100ns = 116444736000000000ULL;
  if (t.QuadPart < kEpoch100ns) {
    return 0;
  }
  return static_cast<qint64>((t.QuadPart - kEpoch100ns) / 10000ULL);
}

}  // namespace win
}  // namespace outlookcom
#endif
