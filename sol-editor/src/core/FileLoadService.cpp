#include "FileLoadService.h"

#include <QtConcurrent/QtConcurrentRun>

FileLoadService::FileLoadService(QObject* parent) : QObject(parent)
{
    connect(&m_watcher, &QFutureWatcher<LoadedText>::finished, this,
            &FileLoadService::onFinished);
}

FileLoadService::~FileLoadService()
{
    cancelAndWait();
}

void FileLoadService::cancelAndWait()
{
    if (m_cancel) {
        m_cancel->store(true);
    }
    if (m_watcher.isRunning()) {
        m_watcher.waitForFinished();
    }
    m_busy = false;
}

void FileLoadService::loadAsync(const QString& path)
{
    if (m_cancel) {
        m_cancel->store(true);
    }
    m_cancel = makeCancelFlag();
    CancelFlag cancel = m_cancel;
    m_busy = true;
    const QFuture<LoadedText> future =
        QtConcurrent::run([path, cancel]() -> LoadedText {
            LoadedText lt;
            lt.path = path;
            const RawFile raw = readBytes(path, cancel);
            if (raw.canceled) {
                lt.canceled = true;
                return lt;
            }
            if (raw.binary) {
                lt.binary = true;
                lt.error = raw.error;
                return lt;
            }
            if (!raw.ok) {
                lt.error = raw.error;
                return lt;
            }
            TextMeta meta;
            lt.text = decodeText(raw.data, &lt.encoding, &meta);
            lt.crlf = raw.crlf;
            lt.bytes = raw.bytes;
            lt.lineEndings = meta.lineEndings;
            lt.decodeError = meta.decodeError;
            lt.ok = true;
            if (meta.decodeError) {
                lt.error = QStringLiteral(
                    "인코딩 오류(대체 문자 U+FFFD)가 감지되어 원본 보존을 위해 "
                    "읽기 전용으로 열었습니다.");
            }
            return lt;
        });
    m_watcher.setFuture(future);
}

void FileLoadService::onFinished()
{
    m_busy = false;
    const LoadedText r = m_watcher.result();
    if (r.canceled) {
        return;
    }
    emit loaded(r);
}
