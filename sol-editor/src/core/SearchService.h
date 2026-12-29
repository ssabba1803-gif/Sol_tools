#pragma once

#include <QFutureWatcher>
#include <QObject>

#include "CancelFlag.h"
#include "SearchTypes.h"

class SearchService : public QObject {
    Q_OBJECT
public:
    explicit SearchService(QObject* parent = nullptr);
    ~SearchService() override;
    void search(const QString& text, const QString& needle,
                bool caseSensitive, quint64 requestId);
    void cancel();
    void cancelAndWait();

signals:
    void found(const SearchOutcome& outcome);

private:
    void onFinished();

    QFutureWatcher<SearchOutcome> m_watcher;
    CancelFlag m_cancel;
};
