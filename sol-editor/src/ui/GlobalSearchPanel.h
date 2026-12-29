#pragma once

#include <QFrame>
#include <QStringList>

#include "core/FolderSearch.h"

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTimer;
class QToolButton;
class QTreeWidget;
class QTreeWidgetItem;

// Folder-wide find / replace panel (Ctrl+Shift+F / Ctrl+Shift+H).
class GlobalSearchPanel : public QFrame {
    Q_OBJECT
public:
    explicit GlobalSearchPanel(QWidget* parent = nullptr);

    void open(const QString& rootDir, bool withReplace, const QString& seed);
    void closePanel();
    void startSearch();
    void applyReplacementDone(int filesWritten, int tabsEdited, int failed);
    bool isReplaceMode() const { return m_replaceMode; }
    QString rootDir() const { return m_root; }
    const FolderSearchOutcome& outcome() const { return m_outcome; }
    QString needle() const;
    QString replacement() const;
    bool caseSensitive() const;
    QLabel* statusLabel() const { return m_status; }
    QTreeWidget* results() const { return m_tree; }

signals:
    void jumpRequested(const QString& path, int line, int col, int len);
    void replaceRequested(const QStringList& paths);
    void closed();

protected:
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void onQueryChanged();
    void onFound(const FolderSearchOutcome& outcome);
    void onItemClicked(QTreeWidgetItem* item, int col);
    void onReplaceClicked();
    void onCloseClicked();

private:
    void rebuildTree();
    QStringList checkedPaths() const;
    void updateStatus();
    void centerOnParent();

    QLabel* m_title = nullptr;
    QLabel* m_rootLabel = nullptr;
    QLineEdit* m_search = nullptr;
    QLineEdit* m_replace = nullptr;
    QCheckBox* m_case = nullptr;
    QPushButton* m_replaceBtn = nullptr;
    QToolButton* m_closeBtn = nullptr;
    QLabel* m_status = nullptr;
    QTreeWidget* m_tree = nullptr;
    QTimer* m_debounce = nullptr;
    FolderSearchService* m_service = nullptr;
    FolderSearchOutcome m_outcome;
    QString m_root;
    bool m_replaceMode = false;
    bool m_searching = false;
    quint64 m_reqId = 0;
};
