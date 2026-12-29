#include "platform/Win32Backend.h"

#ifdef Q_OS_WIN

#include <QCoreApplication>
#include <QFileInfo>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <dwmapi.h>

namespace sdim {
namespace {

struct EnumCtx {
  QList<WindowInfo>* out;
  DWORD ownPid;
  QHash<quint32, QString>* names;
};

QString queryImageName(DWORD pid) {
  HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
  if (h == nullptr) return QString();
  wchar_t buf[1024];
  DWORD len = 1024;
  QString name;
  if (QueryFullProcessImageNameW(h, 0, buf, &len) != 0) {
    name = QFileInfo(QString::fromWCharArray(buf, int(len))).fileName();
  }
  CloseHandle(h);
  return name;
}

QString processNameOf(DWORD pid, QHash<quint32, QString>* cache) {
  const auto it = cache->constFind(quint32(pid));
  if (it != cache->constEnd()) return it.value();
  const QString name = queryImageName(pid);
  cache->insert(quint32(pid), name);
  return name;
}

BOOL CALLBACK enumProc(HWND hwnd, LPARAM lp) {
  EnumCtx* ctx = reinterpret_cast<EnumCtx*>(lp);
  if (IsWindowVisible(hwnd) == FALSE) return TRUE;
  const LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
  if ((ex & WS_EX_TRANSPARENT) != 0) return TRUE;  // own overlay windows
  DWORD cloaked = 0;
  if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, &cloaked,
                                      sizeof(cloaked))) &&
      cloaked != 0) {
    return TRUE;
  }
  DWORD pid = 0;
  GetWindowThreadProcessId(hwnd, &pid);
  RECT rc{};
  const HRESULT hr = DwmGetWindowAttribute(
      hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &rc, sizeof(rc));
  if (FAILED(hr) && GetWindowRect(hwnd, &rc) == FALSE) return TRUE;
  // Clip to the nearest monitor so invisible frame shadows never cover it.
  HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
  MONITORINFO mi{};
  mi.cbSize = sizeof(mi);
  if (mon != nullptr && GetMonitorInfoW(mon, &mi) != FALSE) {
    rc.left = qMax(rc.left, mi.rcMonitor.left);
    rc.top = qMax(rc.top, mi.rcMonitor.top);
    rc.right = qMin(rc.right, mi.rcMonitor.right);
    rc.bottom = qMin(rc.bottom, mi.rcMonitor.bottom);
  }
  if (rc.right <= rc.left || rc.bottom <= rc.top) return TRUE;
  wchar_t title[512];
  const int n = GetWindowTextW(hwnd, title, 512);
  WindowInfo w;
  w.id = reinterpret_cast<quintptr>(hwnd);
  w.pid = quint32(pid);
  w.title = n > 0 ? QString::fromWCharArray(title, n) : QString();
  w.process = processNameOf(pid, ctx->names);
  w.rect.x = rc.left;
  w.rect.y = rc.top;
  w.rect.w = rc.right - rc.left;
  w.rect.h = rc.bottom - rc.top;
  w.visible = true;
  w.iconic = IsIconic(hwnd) != FALSE;
  w.tool = (ex & WS_EX_TOOLWINDOW) != 0;
  w.own = (pid == ctx->ownPid);
  ctx->out->append(w);
  return TRUE;
}

}  // namespace

Win32Backend::Win32Backend() {
  if (QCoreApplication::instance() != nullptr) {
    QCoreApplication::instance()->installNativeEventFilter(this);
  }
}

Win32Backend::~Win32Backend() {
  clearOverlays();
  unregisterHotkeys();
  if (QCoreApplication::instance() != nullptr) {
    QCoreApplication::instance()->removeNativeEventFilter(this);
  }
}

QString Win32Backend::name() const { return QStringLiteral("win32"); }

Snapshot Win32Backend::capture() {
  Snapshot snap;
  // Re-query names every capture: keeps the cache bounded to live windows
  // and prevents stale names after a PID is reused by another process.
  nameCache_.clear();
  EnumCtx ctx{&snap.windows, GetCurrentProcessId(), &nameCache_};
  snap.bounds.x = GetSystemMetrics(SM_XVIRTUALSCREEN);
  snap.bounds.y = GetSystemMetrics(SM_YVIRTUALSCREEN);
  snap.bounds.w = GetSystemMetrics(SM_CXVIRTUALSCREEN);
  snap.bounds.h = GetSystemMetrics(SM_CYVIRTUALSCREEN);
  EnumWindows(enumProc, reinterpret_cast<LPARAM>(&ctx));
  return snap;
}

}  // namespace sdim

#endif  // Q_OS_WIN
