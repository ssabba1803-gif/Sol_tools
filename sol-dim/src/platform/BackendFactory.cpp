#include "platform/StubBackend.h"
#include "platform/WindowBackend.h"

#ifdef Q_OS_WIN
#include "platform/Win32Backend.h"
#endif

namespace sdim {

WindowBackend* createPlatformBackend() {
#ifdef Q_OS_WIN
  return new Win32Backend();
#else
  return new StubBackend();
#endif
}

}  // namespace sdim
