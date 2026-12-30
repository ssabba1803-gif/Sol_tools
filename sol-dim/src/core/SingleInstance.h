#pragma once

#include <QObject>
#include <QString>

class QFileSystemWatcher;
class QLockFile;
class QTimer;

namespace sdim {

// Prevents a second Sol Dim process from dimming windows twice. The first
// process holds a QLockFile; later launches touch a small trigger file that
// the primary watches, then exit immediately.
class SingleInstance : public QObject {
  Q_OBJECT
 public:
  explicit SingleInstance(const QString& name, QObject* parent = nullptr);
  ~SingleInstance() override;

  bool tryAcquire();
  bool isPrimary() const { return lock_ != nullptr; }
  bool notifyExisting();

 signals:
  void showRequested();

 private:
  void armWatcher();
  void pollTrigger();
  QString lockPath() const;
  QString triggerPath() const;
  QString name_;
  QLockFile* lock_ = nullptr;
  QFileSystemWatcher* watcher_ = nullptr;
  QTimer* poll_ = nullptr;
  qint64 lastTriggerSize_ = -1;
};

}  // namespace sdim
