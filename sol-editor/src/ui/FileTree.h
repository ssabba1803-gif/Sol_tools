#pragma once

#include <QTreeWidget>

#include "core/FolderScan.h"

// Lazy folder tree: each directory is scanned on a worker thread when opened.
class FileTree : public QTreeWidget {
    Q_OBJECT
public:
    explicit FileTree(QWidget* parent = nullptr);
    ~FileTree() override;

    void setRootFolder(const QString& path);
    QString rootFolder() const { return m_root; }

signals:
    void fileActivated(const QString& path);

private slots:
    void onItemExpanded(QTreeWidgetItem* item);
    void onItemActivated(QTreeWidgetItem* item, int column);
    void onDirListing(const DirListing& listing);

private:
    void populate(QTreeWidgetItem* parent,
                  const QVector<DirEntryInfo>& entries);
    QTreeWidgetItem* makeItem(const DirEntryInfo& entry);
    QTreeWidgetItem* makeNotice(const QString& text);
    void handleRootListing(const DirListing& listing);
    void showTruncated(QTreeWidgetItem* parent, const DirListing& listing);

    FolderScanService* m_scan = nullptr;
    QString m_root;
    QTreeWidgetItem* m_pendingItem = nullptr;
    QString m_pendingPath;
};
