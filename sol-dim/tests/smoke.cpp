#include <QApplication>
#include <QDir>
#include <QGuiApplication>
#include <QStringList>
#include <iostream>

#include "SmokeShots.h"
#include "ui/SettingsPopup.h"

namespace {

QtMessageHandler g_prevHandler = nullptr;

// The offscreen QPA plugin prints notices for raise()/propagateSizeHints()
// that have no meaning without a display server. Everything else passes on.
void smokeMessageHandler(QtMsgType type, const QMessageLogContext& ctx,
                         const QString& msg) {
  if (msg.startsWith(QStringLiteral("This plugin does not support"))) return;
  if (g_prevHandler != nullptr) g_prevHandler(type, ctx, msg);
}

}  // namespace

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  QApplication::setApplicationName(QStringLiteral("SolDim"));
  const QStringList args = QCoreApplication::arguments();
  const QString outDir = args.size() > 1
                             ? args.at(1)
                             : QDir::currentPath() + QStringLiteral("/smoke");
  QDir().mkpath(outDir);
  SettingsPopup popup;
  if (QGuiApplication::platformName() == QStringLiteral("offscreen")) {
    g_prevHandler = qInstallMessageHandler(smokeMessageHandler);
    popup.setAttribute(Qt::WA_DontShowOnScreen, true);
  }
  smokeSettingsShot(popup, outDir);
  smokePickerShot(popup, outDir);
  if (g_prevHandler != nullptr) qInstallMessageHandler(g_prevHandler);
  if (g_smokeFailures != 0) {
    std::cerr << "sol_dim_smoke: " << g_smokeFailures << " failure(s)\n";
    return 1;
  }
  std::cout << "sol_dim_smoke: PASS (" << outDir.toStdString() << ")\n";
  return 0;
}
