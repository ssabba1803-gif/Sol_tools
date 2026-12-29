#pragma once

#include <QFutureWatcher>
#include <QObject>
#include <QString>
#include <QVector>

#include "CancelFlag.h"
#include "SearchTypes.h"

struct FileMatch {
    QString path;
    QVector<MatchPos> matches;
    QVector<int> lines;
    QVector<int> cols;
    QVector<QString> previews;
};

struct FolderSearchOutcome {
    quint64 requestId = 0;
    QVector<FileMatch> files;
    int totalMatches = 0;
    int scannedFiles = 0;
    int skippedFiles = 0;
    bool canceled = false;
    bool fileLimitHit = false;
    bool matchLimitHit = false;
    QString root;
    QString error;
};

inline constexpr int kMaxFolderFiles = 1500;
inline constexpr int kMaxFolderMatches = 20000;

FolderSearchOutcome searchFolderSync(const QString& root,
                                     const QString& needle,
                                     bool caseSensitive,
                                     const CancelFlag& cancel);

class FolderSearchService : public QObject {
    Q_OBJECT
public:
    explicit FolderSearchService(QObject* parent = nullptr);
    ~FolderSearchService() override;
    void search(const QString& root, const QString& needle,
                bool caseSensitive, quint64 requestId);
    void cancel();
    void cancelAndWait();

signals:
    void found(const FolderSearchOutcome& outcome);

private:
    void onFinished();

    QFutureWatcher<FolderSearchOutcome> m_watcher;
    CancelFlag m_cancel;
};
