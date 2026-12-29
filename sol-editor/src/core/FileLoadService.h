#pragma once

#include <QFutureWatcher>
#include <QObject>
#include <QString>

#include "CancelFlag.h"
#include "TextIo.h"

struct LoadedText {
    QString path;
    QString text;
    bool crlf = false;
    TextEncoding encoding = TextEncoding::Utf8;
    QVector<bool> lineEndings;
    bool decodeError = false;
    bool ok = false;
    bool canceled = false;
    bool binary = false;
    qint64 bytes = 0;
    QString error;
};

class FileLoadService : public QObject {
    Q_OBJECT
public:
    explicit FileLoadService(QObject* parent = nullptr);
    ~FileLoadService() override;
    void loadAsync(const QString& path);
    void cancelAndWait();
    bool isBusy() const { return m_busy; }

signals:
    void loaded(const LoadedText& result);

private:
    void onFinished();

    QFutureWatcher<LoadedText> m_watcher;
    CancelFlag m_cancel;
    bool m_busy = false;
};
