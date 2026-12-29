#pragma once

#include <QString>
#include <QStringList>
#include <QVector>
#include <QWidget>

#include "core/DiffEngine.h"

class EditorWidget;
class QFileSystemWatcher;
class QLabel;
class QSplitter;
class QTimer;
class QToolButton;

// v1.2 side-by-side split diff view (line-fixed / smart align, live reload).
class DiffView : public QWidget {
    Q_OBJECT
public:
    explicit DiffView(QWidget* parent = nullptr);
    ~DiffView() override;

    bool openPair(const QString& leftPath, const QString& rightPath);
    QString leftPath() const { return m_leftPath; }
    QString rightPath() const { return m_rightPath; }
    DiffMode mode() const { return m_mode; }
    bool ignoreWs() const { return m_ignoreWs; }
    bool liveEnabled() const { return m_live; }
    int diffCount() const { return m_result.blocks.size(); }
    int currentBlock() const { return m_blockIndex; }
    const DiffResult& result() const { return m_result; }
    EditorWidget* leftPane() const { return m_left; }
    EditorWidget* rightPane() const { return m_right; }
    QLabel* badgeLabel() const { return m_badge; }
    QLabel* titleLabel() const { return m_title; }
    QToolButton* button(const QString& name) const;

    void setMode(DiffMode mode);
    void setIgnoreWs(bool on);
    void setLiveEnabled(bool on);
    void gotoNextDiff(bool forward);
    void recompute();
    void reloadFromDisk(bool keepScroll);

signals:
    void closed();

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void onWatchChanged(const QString& path);
    void onWatchTimeout();

private:
    void buildUi();
    void dropFiles(const QStringList& files, int x);
    void applyOverlays();
    void updateHeader();
    void updateWatcher();
    void syncOtherPane(bool fromLeft, int topLine);
    void jumpToBlock(int idx);
    void updateModeButtons();

    EditorWidget* m_left = nullptr;
    EditorWidget* m_right = nullptr;
    QSplitter* m_split = nullptr;
    QLabel* m_title = nullptr;
    QLabel* m_badge = nullptr;
    QLabel* m_leftPathLabel = nullptr;
    QLabel* m_rightPathLabel = nullptr;
    QToolButton* m_prevBtn = nullptr;
    QToolButton* m_nextBtn = nullptr;
    QToolButton* m_wsBtn = nullptr;
    QToolButton* m_fixedBtn = nullptr;
    QToolButton* m_smartBtn = nullptr;
    QToolButton* m_liveBtn = nullptr;
    QToolButton* m_closeBtn = nullptr;
    QFileSystemWatcher* m_watcher = nullptr;
    QTimer* m_watchTimer = nullptr;
    QString m_leftPath;
    QString m_rightPath;
    QString m_leftText;
    QString m_rightText;
    DiffMode m_mode = DiffMode::Smart;
    bool m_ignoreWs = false;
    bool m_live = true;
    bool m_syncing = false;
    int m_blockIndex = -1;
    DiffResult m_result;
    QVector<int> m_leftToRow;
    QVector<int> m_rightToRow;
};
