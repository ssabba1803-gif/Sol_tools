#include "TokenIndexService.h"

#include <QtConcurrent/QtConcurrentRun>

TokenIndexService::TokenIndexService(QObject* parent) : QObject(parent)
{
    connect(&m_watcher, &QFutureWatcher<Result>::finished, this,
            &TokenIndexService::onFinished);
}

TokenIndexService::~TokenIndexService()
{
    cancelAndWait();
}

void TokenIndexService::cancelAndWait()
{
    if (m_cancel) {
        m_cancel->store(true);
    }
    if (m_watcher.isRunning()) {
        m_watcher.waitForFinished();
    }
}

void TokenIndexService::start(const QString& text, quint64 version)
{
    if (m_cancel) {
        m_cancel->store(true);
    }
    m_cancel = makeCancelFlag();
    CancelFlag cancel = m_cancel;
    const QFuture<Result> future =
        QtConcurrent::run([text, version, cancel]() -> Result {
            Result r;
            r.version = version;
            if (cancel->load()) {
                return r;
            }
            auto idx = std::make_shared<TokenIndex>();
            idx->build(text);
            if (cancel->load()) {
                return r;
            }
            r.index = std::move(idx);
            return r;
        });
    m_watcher.setFuture(future);
}

void TokenIndexService::onFinished()
{
    const Result r = m_watcher.result();
    if (!r.index) {
        return;
    }
    emit indexed(r.version, r.index);
}
