#include "QuickOpenService.h"

#include <QtConcurrent/QtConcurrentRun>

QuickOpenService::QuickOpenService(QObject* parent) : QObject(parent)
{
    connect(&m_watcher, &QFutureWatcher<QuickScanResult>::finished, this,
            &QuickOpenService::onFinished);
}

QuickOpenService::~QuickOpenService()
{
    cancelAndWait();
}

void QuickOpenService::cancelAndWait()
{
    if (m_cancel) {
        m_cancel->store(true);
    }
    if (m_watcher.isRunning()) {
        m_watcher.waitForFinished();
    }
}

void QuickOpenService::scan(const QString& root)
{
    if (m_cancel) {
        m_cancel->store(true);
    }
    m_cancel = makeCancelFlag();
    CancelFlag cancel = m_cancel;
    const QFuture<QuickScanResult> future =
        QtConcurrent::run([root, cancel]() {
            QuickScanResult r;
            r.root = root;
            r.files = scanQuickFiles(root, cancel);
            return r;
        });
    m_watcher.setFuture(future);
}

void QuickOpenService::onFinished()
{
    const QuickScanResult r = m_watcher.result();
    if (m_cancel && m_cancel->load()) {
        return;
    }
    emit scanned(r.root, r.files);
}
