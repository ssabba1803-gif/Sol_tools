#include "core/SingleInstance.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QLockFile>
#include <QTimer>

namespace sdim {
namespace {

bool writeTrigger(const QString& path) {
  QFile f(path);
  if (!f.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
    return false;
  }
  f.write("show\n");
  f.flush();
  f.close();
  return true;
}

}  // namespace

SingleInstance::SingleInstance(const QString& name, QObject* parent)
    : QObject(parent), name_(name) {}

SingleInstance::~SingleInstance() {
  delete watcher_;
  watcher_ = nullptr;
  if (lock_ != nullptr) {
    QFile::remove(triggerPath());
    lock_->unlock();
    delete lock_;
    lock_ = nullptr;
  }
}

QString SingleInstance::lockPath() const {
  return QDir::tempPath() + QLatin1Char('/') + name_ + ".lock";
}

QString SingleInstance::triggerPath() const {
  return QDir::tempPath() + QLatin1Char('/') + name_ + ".show";
}

bool SingleInstance::tryAcquire() {
  if (lock_ != nullptr) return true;
  auto* lock = new QLockFile(lockPath());
  lock->setStaleLockTime(0);
  if (!lock->tryLock(0)) {
    delete lock;
    return false;
  }
  lock_ = lock;
  QFile::remove(triggerPath());
  writeTrigger(triggerPath());
#ifdef Q_OS_WIN
  // Qt's Windows QFileSystemWatcher can miss the first write to a fresh
  // trigger file, so poll the trigger file size on a short timer instead.
  lastTriggerSize_ = QFileInfo(triggerPath()).size();
  poll_ = new QTimer(this);
  poll_->setInterval(200);
  connect(poll_, &QTimer::timeout, this, &SingleInstance::pollTrigger);
  poll_->start();
#else
  watcher_ = new QFileSystemWatcher(this);
  connect(watcher_, &QFileSystemWatcher::fileChanged, this,
          [this](const QString&) {
            armWatcher();
            emit showRequested();
          });
  armWatcher();
#endif
  return true;
}

void SingleInstance::pollTrigger() {
  const qint64 size = QFileInfo(triggerPath()).size();
  if (size != lastTriggerSize_) {
    lastTriggerSize_ = size;
    emit showRequested();
  }
}

void SingleInstance::armWatcher() {
  if (watcher_ == nullptr) return;
  const bool watched = watcher_->files().contains(triggerPath());
  if (watched || !QFile::exists(triggerPath())) return;
  watcher_->addPath(triggerPath());
}

bool SingleInstance::notifyExisting() { return writeTrigger(triggerPath()); }

}  // namespace sdim
