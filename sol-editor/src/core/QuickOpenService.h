#pragma once

#include <QFutureWatcher>
#include <QObject>
#include <QString>
#include <QVector>

#include "CancelFlag.h"
#include "QuickOpenIndex.h"

struct QuickScanResult {
    QString root;
    QVector<QuickFile> files;
};

class QuickOpenService : public QObject {
    Q_OBJECT
public:
    explicit QuickOpenService(QObject* parent = nullptr);
    ~QuickOpenService() override;
    void scan(const QString& root);
    void cancelAndWait();
    bool isBusy() const { return m_watcher.isRunning(); }

signals:
    void scanned(const QString& root, const QVector<QuickFile>& files);

private:
    void onFinished();

    QFutureWatcher<QuickScanResult> m_watcher;
    CancelFlag m_cancel;
};
