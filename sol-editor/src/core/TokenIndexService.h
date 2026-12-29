#pragma once

#include <QFutureWatcher>
#include <QObject>
#include <atomic>
#include <memory>

#include "CancelFlag.h"
#include "TokenIndex.h"

class TokenIndexService : public QObject {
    Q_OBJECT
public:
    explicit TokenIndexService(QObject* parent = nullptr);
    ~TokenIndexService() override;
    void start(const QString& text, quint64 version);
    void cancelAndWait();

signals:
    void indexed(quint64 version, std::shared_ptr<const TokenIndex> index);

private:
    struct Result {
        quint64 version = 0;
        std::shared_ptr<const TokenIndex> index;
    };
    void onFinished();

    QFutureWatcher<Result> m_watcher;
    CancelFlag m_cancel;
};
