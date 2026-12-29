#include <QApplication>
#include <QDir>
#include <QFont>
#include <QTemporaryDir>
#include <QThread>
#include <iostream>

#include "core/AppPaths.h"
#include "core/ChatStore.h"
#include "core/Settings.h"
#include "net/ChatClient.h"
#include "session/ChatSession.h"
#include "ui/AppIcon.h"
#include "ui/MainWindow.h"
#include "ui/Theme.h"

namespace {

const char* const kAppName = "Qwen Launcher";
const char* const kAppVersion = "1.1.0";

void pumpEvents(int ms) {
  for (int i = 0; i < ms / 20; ++i) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    QThread::msleep(20);
  }
}

int runSelfTest(QApplication& app) {
  QTemporaryDir tmp;
  if (!tmp.isValid()) {
    std::cerr << "self-test: temp dir failed\n";
    return 2;
  }
  MainWindow w(tmp.path());
  w.resize(1100, 720);
  w.show();
  pumpEvents(80);

  if (w.windowTitle() != QStringLiteral("Qwen Launcher")) {
    std::cerr << "self-test: bad window title\n";
    return 3;
  }
  if (!appicon::usesResourceIcon()) {
    std::cerr << "self-test: Qwen icon resource missing\n";
    return 9;
  }
  const AppSettings s = w.settings();
  if (!s.baseUrl.isEmpty() || s.thinking || !s.quietNotify ||
      s.toastPopup || s.promptPreset != 0 || s.maxHistoryTurns != 6 ||
      s.autoMode || s.maxAutoSteps != 8) {
    std::cerr << "self-test: bad default settings\n";
    return 3;
  }
  const qint64 baseKey = w.windowIcon().cacheKey();
  w.setDoneBadge(true);
  const qint64 badgeKey = w.windowIcon().cacheKey();
  if (!w.hasDoneBadge() || baseKey == badgeKey) {
    std::cerr << "self-test: badge icon did not change\n";
    return 4;
  }
  w.setDoneBadge(false);
  if (w.hasDoneBadge() || w.windowIcon().cacheKey() != baseKey) {
    std::cerr << "self-test: badge icon did not restore\n";
    return 5;
  }

  // Empty Base URL -> sending must produce zero network requests.
  w.session()->send(QStringLiteral("안녕"), QStringLiteral("안녕"), {});
  pumpEvents(250);
  if (w.client()->requestCount() != 0) {
    std::cerr << "self-test: offline request was sent\n";
    return 6;
  }
  if (w.session()->isStreaming()) {
    std::cerr << "self-test: still streaming after offline error\n";
    return 7;
  }

  AppSettings saved = s;
  saved.modelId = QStringLiteral("qwen-test");
  saved.promptPreset = 1;
  saved.maxHistoryTurns = 4;
  saved.quietNotify = false;
  saved.toastPopup = true;
  saved.autoMode = true;
  saved.maxAutoSteps = 12;
  saved.workDir = QStringLiteral("/home/sol/work");
  const QString f = QDir(tmp.path()).filePath(QStringLiteral("rt.ini"));
  saved.save(f);
  const AppSettings back = AppSettings::load(f);
  if (back.modelId != saved.modelId || back.promptPreset != 1 ||
      back.maxHistoryTurns != 4 || back.quietNotify || !back.toastPopup ||
      !back.autoMode || back.maxAutoSteps != 12 ||
      back.workDir != saved.workDir) {
    std::cerr << "self-test: settings roundtrip failed\n";
    return 8;
  }
  Q_UNUSED(app);
  std::cout << "qwen-launcher self-test: OK (offline=0 requests, "
               "badge toggle OK, defaults OK, icon OK)\n";
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  for (int i = 1; i < argc; ++i) {
    const QString a = QString::fromLocal8Bit(argv[i]);
    if (a == QLatin1String("--version")) {
      std::cout << kAppName << " " << kAppVersion << "\n";
      return 0;
    }
    if (a == QLatin1String("--help")) {
      std::cout << kAppName
                << " — lightweight local Qwen desktop launcher\n"
                   "Usage: qwen-launcher [--version] [--help] "
                   "[--self-test]\n";
      return 0;
    }
  }
  QApplication app(argc, argv);
  app.setOrganizationName(QStringLiteral("QwenLauncher"));
  app.setApplicationName(QStringLiteral("QwenLauncher"));
  app.setApplicationVersion(QString::fromLatin1(kAppVersion));
  QFont font = app.font();
  font.setFamilies({QStringLiteral("Noto Sans CJK KR"),
                    QStringLiteral("Malgun Gothic"),
                    QStringLiteral("Segoe UI")});
  font.setPointSize(10);
  app.setFont(font);
  app.setStyleSheet(theme::appStyle());
  app.setWindowIcon(appicon::base());
  appicon::usesResourceIcon();

  for (int i = 1; i < argc; ++i) {
    const QString a = QString::fromLocal8Bit(argv[i]);
    if (a == QLatin1String("--self-test")) {
      return runSelfTest(app);
    }
  }
  MainWindow w;
  w.show();
  return app.exec();
}
