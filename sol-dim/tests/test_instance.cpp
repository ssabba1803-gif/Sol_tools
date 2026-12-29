#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QRandomGenerator>
#include <QThread>

#include "Check.h"
#include "core/SingleInstance.h"

namespace {

bool pumpUntil(bool& flag, int timeoutMs) {
  QElapsedTimer timer;
  timer.start();
  while (!flag && timer.elapsed() < timeoutMs) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    QThread::msleep(5);
  }
  return flag;
}

}  // namespace

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  const QString name = QStringLiteral("sol_dim_test_%1_%2")
                           .arg(QCoreApplication::applicationPid())
                           .arg(QRandomGenerator::global()->generate());
  {
    sdim::SingleInstance primary(name);
    CHECK(primary.tryAcquire());
    CHECK(primary.isPrimary());
    CHECK(primary.tryAcquire());

    bool shown = false;
    QObject::connect(&primary, &sdim::SingleInstance::showRequested,
                     [&shown]() { shown = true; });
    sdim::SingleInstance second(name);
    CHECK(!second.tryAcquire());
    CHECK(!second.isPrimary());
    CHECK(second.notifyExisting());
    CHECK(pumpUntil(shown, 1500));

    shown = false;
    CHECK(second.notifyExisting());
    CHECK(pumpUntil(shown, 1500));
  }
  // After the primary exits, a fresh process can acquire the guard.
  sdim::SingleInstance again(name);
  CHECK(again.tryAcquire());
  CHECK(again.isPrimary());
  return finishTest("sol_dim_instance_tests");
}
