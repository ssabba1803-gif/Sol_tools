#include <QApplication>
#include <QCoreApplication>
#include <QFont>
#include <iostream>

#include "app/CliRunner.h"
#include "core/AppPaths.h"
#include "ui/IconLoader.h"
#include "ui/MainWindow.h"
#include "ui/Theme.h"

int main(int argc, char** argv) {
  const CliOptions cli = parseCli(argc, argv);
  if (cli.version) {
    std::cout << "Sol Mail 1.3.0\n";
    return 0;
  }
  if (cli.help) {
    printHelp();
    return 0;
  }
  if (!cli.dataDir.isEmpty()) {
    apppaths::setDataDirOverride(cli.dataDir);
  }
  if (cli.selfTest) {
    QCoreApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("SolMail"));
    app.setApplicationName(QStringLiteral("SolMail"));
    return runSelfTest();
  }
  if (isHeadless(cli)) {
    QCoreApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("SolMail"));
    app.setApplicationName(QStringLiteral("SolMail"));
    return runHeadless(cli);
  }
  QApplication app(argc, argv);
  app.setOrganizationName(QStringLiteral("SolMail"));
  app.setApplicationName(QStringLiteral("SolMail"));
  app.setApplicationVersion(QStringLiteral("1.3.0"));
  QFont font = app.font();
  font.setFamilies({QStringLiteral("Arial Narrow"),
                    QStringLiteral("Pretendard"),
                    QStringLiteral("Malgun Gothic")});
  font.setPointSize(10);
  app.setFont(font);
  app.setStyleSheet(theme::appStyle());
  app.setWindowIcon(iconloader::appIcon());
  MainWindow w;
  w.show();
  return app.exec();
}
