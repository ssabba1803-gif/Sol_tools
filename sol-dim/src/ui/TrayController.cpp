#include "ui/TrayController.h"

#include <QAction>
#include <QMenu>
#include <QSystemTrayIcon>

#include "ui/IconFactory.h"

TrayController::TrayController(QObject* parent) : QObject(parent) {
  tray_ = new QSystemTrayIcon(iconfactory::appIcon(), this);
  tray_->setToolTip(QStringLiteral("Sol Dim — 창별 다크 오버레이"));
  menu_ = new QMenu;
  openAct_ = menu_->addAction(QString());
  toggleAct_ = menu_->addAction(QString());
  menu_->addSeparator();
  QAction* quitAct = menu_->addAction(QStringLiteral("종료"));
  tray_->setContextMenu(menu_);
  connect(openAct_, &QAction::triggered, this, &TrayController::popupRequested);
  connect(toggleAct_, &QAction::triggered, this,
          &TrayController::toggleOverlayRequested);
  connect(quitAct, &QAction::triggered, this, &TrayController::quitRequested);
  connect(tray_, &QSystemTrayIcon::activated, this,
          [this](QSystemTrayIcon::ActivationReason reason) {
            if (reason == QSystemTrayIcon::Trigger ||
                reason == QSystemTrayIcon::DoubleClick) {
              emit popupRequested();
            }
          });
  updateTexts();
  tray_->show();
}

TrayController::~TrayController() {
  tray_->hide();
  delete menu_;
}

bool TrayController::available() const {
  return QSystemTrayIcon::isSystemTrayAvailable();
}

void TrayController::setHotkeys(const QString& popup, const QString& toggle) {
  popupHotkey_ = popup;
  toggleHotkey_ = toggle;
  updateTexts();
}

void TrayController::setOverlayEnabled(bool on) {
  overlayEnabled_ = on;
  updateTexts();
}

void TrayController::updateTexts() {
  openAct_->setText(QStringLiteral("설정 열기\t%1").arg(popupHotkey_));
  toggleAct_->setText(
      QStringLiteral("%1\t%2")
          .arg(overlayEnabled_ ? QStringLiteral("오버레이 끄기")
                               : QStringLiteral("오버레이 켜기"),
               toggleHotkey_));
  tray_->setToolTip(
      QStringLiteral("Sol Dim — 오버레이 %1").arg(
          overlayEnabled_ ? QStringLiteral("ON") : QStringLiteral("OFF")));
}
