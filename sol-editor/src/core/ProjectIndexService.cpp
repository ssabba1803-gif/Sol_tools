#include "ProjectIndexService.h"

#include <QtConcurrent/QtConcurrentRun>

ProjectIndexService::ProjectIndexService(QObject* parent) : QObject(parent)
{
    connect(&m_watcher, &QFutureWatcher<ProjectIndexResult>::finished, this,
            &ProjectIndexService::onFinished);
}

ProjectIndexService::~ProjectIndexService()
{
    cancelAndWait();
}

void ProjectIndexService::cancelAndWait()
{
    if (m_cancel) {
        m_cancel->store(true);
    }
    if (m_watcher.isRunning()) {
        m_watcher.waitForFinished();
    }
}

void ProjectIndexService::build(const QString& root)
{
    if (m_cancel) {
        m_cancel->store(true);
    }
    m_cancel = makeCancelFlag();
    CancelFlag cancel = m_cancel;
    const QFuture<ProjectIndexResult> future =
        QtConcurrent::run([root, cancel]() {
            ProjectIndexResult r;
            r.root = root;
            r.index = scanProject(root, cancel);
            return r;
        });
    m_watcher.setFuture(future);
}

void ProjectIndexService::onFinished()
{
    const ProjectIndexResult r = m_watcher.result();
    if (m_cancel && m_cancel->load()) {
        return;
    }
    emit indexed(r.root, r.index);
}
