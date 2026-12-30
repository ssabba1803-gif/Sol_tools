#include <QApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFont>
#include <QStringList>
#include <QTextStream>

#include "app/SolDimApp.h"
#include "core/SingleInstance.h"
#include "ui/IconFactory.h"

namespace {

QString instanceName() {
  // qHash is seeded per process; a stable digest keeps the single-instance
  // key identical across launches and platforms.
  const QByteArray digest = QCryptographicHash::hash(
      QDir::homePath().toUtf8(), QCryptographicHash::Sha256).toHex();
  const QString user = QString::fromLatin1(digest.left(16));
  return QStringLiteral("SolDim-Instance-v1-") + user;
}

}  // namespace

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  QApplication::setApplicationName(QStringLiteral("SolDim"));
  QApplication::setOrganizationName(QStringLiteral("SolDim"));
  QApplication::setApplicationVersion(QStringLiteral("1.0.0"));
  QApplication::setQuitOnLastWindowClosed(false);
  QApplication::setWindowIcon(iconfactory::appIcon());
  QFont font = app.font();
  font.setFamilies({QStringLiteral("Arial Narrow"),
                    QStringLiteral("Pretendard"),
                    QStringLiteral("Malgun Gothic")});
  app.setFont(font);
  const QStringList args = QCoreApplication::arguments();
  if (args.contains(QStringLiteral("--version"))) {
    QTextStream(stdout) << "Sol Dim 1.0.0\n";
    return 0;
  }
  sdim::SingleInstance instance(instanceName());
  if (!instance.tryAcquire()) {
    instance.notifyExisting();
    return 0;
  }
  SolDimApp controller;
  if (!controller.start()) return 1;
  QObject::connect(&instance, &sdim::SingleInstance::showRequested,
                   &controller, &SolDimApp::showPopup);
  return app.exec();
}
