#pragma once

#include <QAbstractNativeEventFilter>
#include <QHash>

#include "platform/WindowBackend.h"

#ifdef Q_OS_WIN
namespace sdim {

class Win32Backend : public WindowBackend, public QAbstractNativeEventFilter {
 public:
  struct Overlay;  // opaque; defined in Win32Overlays.cpp

  Win32Backend();
  ~Win32Backend() override;

  QString name() const override;
  Snapshot capture() override;
  void syncOverlays(const QList<OverlaySpec>& specs) override;
  void clearOverlays() override;
  bool registerHotkeys(const QString& popup, const QString& toggle,
                       QString* error) override;
  void unregisterHotkeys() override;
  void setHotkeyHandler(HotkeyHandler handler) override;
  bool autostartEnabled() const override;
  bool setAutostart(bool on) override;

  bool nativeEventFilter(const QByteArray& eventType, void* message,
                         qintptr* result) override;

 private:
  HotkeyHandler handler_;
  QList<Overlay*> overlays_;
  QHash<quint32, QString> nameCache_;
  int popupVk_ = 0;
  int toggleVk_ = 0;
};

}  // namespace sdim
#endif
