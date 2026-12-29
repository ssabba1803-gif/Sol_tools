#pragma once

#include <QObject>

class QAction;
class QMenu;
class QSystemTrayIcon;

// Tray-only presence: no taskbar button anywhere (the app has no main window
// and the popup is a Qt::Tool window). Left click toggles the settings popup.
class TrayController : public QObject {
  Q_OBJECT
 public:
  explicit TrayController(QObject* parent = nullptr);
  ~TrayController() override;
  bool available() const;
  void setHotkeys(const QString& popup, const QString& toggle);
  void setOverlayEnabled(bool on);

 signals:
  void popupRequested();
  void toggleOverlayRequested();
  void quitRequested();

 private:
  void updateTexts();
  QSystemTrayIcon* tray_ = nullptr;
  QMenu* menu_ = nullptr;
  QAction* openAct_ = nullptr;
  QAction* toggleAct_ = nullptr;
  QString popupHotkey_ = QStringLiteral("F7");
  QString toggleHotkey_ = QStringLiteral("Ctrl+Alt+D");
  bool overlayEnabled_ = true;
};
