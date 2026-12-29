#include "SearchService.h"

#include <QtConcurrent/QtConcurrentRun>

#include "SearchUtil.h"

SearchService::SearchService(QObject* parent) : QObject(parent)
{
    connect(&m_watcher, &QFutureWatcher<SearchOutcome>::finished, this,
            &SearchService::onFinished);
}

SearchService::~SearchService()
{
    cancelAndWait();
}

void SearchService::cancel()
{
    if (m_cancel) {
        m_cancel->store(true);
    }
}

void SearchService::cancelAndWait()
{
    cancel();
    if (m_watcher.isRunning()) {
        m_watcher.waitForFinished();
    }
}

void SearchService::search(const QString& text, const QString& needle,
                           bool caseSensitive, quint64 requestId)
{
    cancel();
    m_cancel = makeCancelFlag();
    CancelFlag cancel = m_cancel;
    const QFuture<SearchOutcome> future = QtConcurrent::run(
        [text, needle, caseSensitive, requestId, cancel]() -> SearchOutcome {
            SearchOutcome out;
            out.requestId = requestId;
            if (cancel->load()) {
                out.canceled = true;
                return out;
            }
            out.matches = runSearch(text, needle, caseSensitive, cancel,
                                    &out.truncated);
            out.canceled = cancel->load();
            return out;
        });
    m_watcher.setFuture(future);
}

void SearchService::onFinished()
{
    const SearchOutcome outcome = m_watcher.result();
    if (outcome.canceled) {
        return;
    }
    emit found(outcome);
}
