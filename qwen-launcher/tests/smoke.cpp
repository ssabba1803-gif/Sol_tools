#include <QApplication>
#include <QDir>
#include <QFont>
#include <QTemporaryDir>
#include <iostream>

#include "SmokeShots.h"
#include "core/Settings.h"
#include "ui/MainWindow.h"
#include "ui/Theme.h"

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  app.setOrganizationName(QStringLiteral("QwenLauncher"));
  app.setApplicationName(QStringLiteral("QwenLauncher"));
  QFont font = app.font();
  font.setFamilies({QStringLiteral("Noto Sans CJK KR"),
                    QStringLiteral("Malgun Gothic"),
                    QStringLiteral("Segoe UI")});
  font.setPointSize(10);
  app.setFont(font);
  app.setStyleSheet(theme::appStyle());

  const QString outDir =
      argc > 1 ? QString::fromLocal8Bit(argv[1])
               : QDir(QDir(QStringLiteral(QWEN_SOURCE_DIR)).filePath(".."))
                     .filePath(QStringLiteral("scratch/qwen_launcher/smoke"));
  QDir().mkpath(outDir);
  QTemporaryDir tmp;
  int failures = 0;

  MainWindow w(tmp.path());
  w.resize(1280, 800);
  w.show();
  smokeFirstRun(w, outDir, failures);

  AppSettings s;
  s.baseUrl = QStringLiteral("http://10.10.20.30:8000/v1");
  s.apiKey = QStringLiteral("sk-local-demo-key-1234");
  s.sshHost = QStringLiteral("sol@10.10.20.30");
  s.pathMap = QStringLiteral("Z:\\\\ -> /home/sol/work/");
  s.workDir = QStringLiteral("/home/sol/work");
  w.applySettings(s);
  w.drawer()->load(s);
  smokePump(60);
  QWidget* hint = smokeNamed(w.titleBar(), "setupHint");
  smokeCheck(failures, hint && !hint->isVisible(),
             "hint hidden when connected");
  smokeBrandIcon(w, outDir, failures);
  smokeChatAndDrawer(w, s, outDir, failures);
  smokeCards(w, s, outDir, failures);

  if (failures > 0) {
    return 1;
  }
  std::cout << "qwen_chat_smoke: PASS -> " << outDir.toStdString() << "\n";
  return 0;
}
