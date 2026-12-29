#pragma once

#include <QFutureWatcher>
#include <QObject>
#include <QString>
#include <memory>

#include "CancelFlag.h"
#include "ProjectIndex.h"

struct ProjectIndexResult {
    QString root;
    std::shared_ptr<ProjectIndex> index;
};

class ProjectIndexService : public QObject {
    Q_OBJECT
public:
    explicit ProjectIndexService(QObject* parent = nullptr);
    ~ProjectIndexService() override;
    void build(const QString& root);
    void cancelAndWait();
    bool isBusy() const { return m_watcher.isRunning(); }

signals:
    void indexed(const QString& root, std::shared_ptr<ProjectIndex> index);

private:
    void onFinished();

    QFutureWatcher<ProjectIndexResult> m_watcher;
    CancelFlag m_cancel;
};
