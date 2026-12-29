#pragma once

#include <QFutureWatcher>
#include <QObject>
#include <QString>
#include <QVector>

#include "CancelFlag.h"

struct DirEntryInfo {
    QString name;
    QString absPath;
    bool isDir = false;
};

struct DirListing {
    QString path;
    QVector<DirEntryInfo> entries;
    int totalCount = 0;
    bool ok = false;
    bool canceled = false;
    bool truncated = false;
    QString error;
};

DirListing scanDirSync(const QString& dirPath, const CancelFlag& cancel);

class FolderScanService : public QObject {
    Q_OBJECT
public:
    explicit FolderScanService(QObject* parent = nullptr);
    ~FolderScanService() override;
    void scan(const QString& dirPath);
    void cancelAndWait();

signals:
    void scanned(const DirListing& listing);

private:
    void onFinished();

    QFutureWatcher<DirListing> m_watcher;
    CancelFlag m_cancel;
};
