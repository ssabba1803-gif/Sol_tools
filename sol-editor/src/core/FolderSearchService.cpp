#include "FolderSearch.h"

#include <QtConcurrent/QtConcurrentRun>

FolderSearchService::FolderSearchService(QObject* parent) : QObject(parent)
{
    connect(&m_watcher, &QFutureWatcher<FolderSearchOutcome>::finished, this,
            &FolderSearchService::onFinished);
}

FolderSearchService::~FolderSearchService()
{
    cancelAndWait();
}

void FolderSearchService::cancel()
{
    if (m_cancel) {
        m_cancel->store(true);
    }
}

void FolderSearchService::cancelAndWait()
{
    cancel();
    if (m_watcher.isRunning()) {
        m_watcher.waitForFinished();
    }
}

void FolderSearchService::search(const QString& root, const QString& needle,
                                 bool caseSensitive, quint64 requestId)
{
    cancel();
    m_cancel = makeCancelFlag();
    CancelFlag cancel = m_cancel;
    const QFuture<FolderSearchOutcome> future = QtConcurrent::run(
        [root, needle, caseSensitive, requestId, cancel]() {
            FolderSearchOutcome out =
                searchFolderSync(root, needle, caseSensitive, cancel);
            out.requestId = requestId;
            out.canceled = out.canceled || cancel->load();
            return out;
        });
    m_watcher.setFuture(future);
}

void FolderSearchService::onFinished()
{
    const FolderSearchOutcome outcome = m_watcher.result();
    if (outcome.canceled) {
        return;
    }
    emit found(outcome);
}
