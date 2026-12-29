#include "FileTree.h"

#include <QFileInfo>

#include "core/FileKinds.h"
#include "core/Theme.h"

namespace {
constexpr int kPathRole = Qt::UserRole;
constexpr int kPlaceholderRole = Qt::UserRole + 1;
}  // namespace

FileTree::FileTree(QWidget* parent) : QTreeWidget(parent)
{
    setObjectName(QStringLiteral("fileTree"));
    setHeaderHidden(true);
    setColumnCount(1);
    setIconSize(QSize(16, 16));
    setIndentation(14);
    setAnimated(false);
    setUniformRowHeights(true);
    setRootIsDecorated(true);
    setFrameShape(QFrame::NoFrame);
    m_scan = new FolderScanService(this);
    connect(m_scan, &FolderScanService::scanned, this, &FileTree::onDirListing);
    connect(this, &QTreeWidget::itemExpanded, this, &FileTree::onItemExpanded);
    connect(this, &QTreeWidget::itemClicked, this,
            &FileTree::onItemActivated);
    connect(this, &QTreeWidget::itemActivated, this,
            &FileTree::onItemActivated);
}

FileTree::~FileTree()
{
    m_scan->cancelAndWait();
}

void FileTree::setRootFolder(const QString& path)
{
    m_scan->cancelAndWait();
    m_pendingItem = nullptr;
    m_pendingPath.clear();
    m_root = path;
    clear();
    m_scan->scan(path);
}

QTreeWidgetItem* FileTree::makeItem(const DirEntryInfo& entry)
{
    auto* item = new QTreeWidgetItem();
    item->setText(0, entry.name);
    item->setData(0, kPathRole, entry.absPath);
    item->setIcon(0, Theme::fileIcon(entry.isDir, detectKind(entry.name)));
    item->setToolTip(0, entry.absPath);
    if (entry.isDir) {
        auto* dummy = new QTreeWidgetItem();
        dummy->setData(0, kPlaceholderRole, true);
        item->addChild(dummy);
    }
    return item;
}

void FileTree::populate(QTreeWidgetItem* parent,
                        const QVector<DirEntryInfo>& entries)
{
    for (const DirEntryInfo& e : entries) {
        QTreeWidgetItem* item = makeItem(e);
        if (parent) {
            parent->addChild(item);
        } else {
            addTopLevelItem(item);
        }
    }
}

void FileTree::onDirListing(const DirListing& listing)
{
    if (listing.path == m_root) {
        handleRootListing(listing);
        return;
    }
    if (!m_pendingItem || listing.path != m_pendingPath) {
        return;
    }
    QTreeWidgetItem* item = m_pendingItem;
    m_pendingItem = nullptr;
    m_pendingPath.clear();
    while (item->childCount() > 0) {
        delete item->takeChild(0);
    }
    if (!listing.ok) {
        const QString msg = listing.error.isEmpty()
            ? QStringLiteral("폴더를 열 수 없습니다.")
            : listing.error;
        item->addChild(makeNotice(msg));
        item->setExpanded(true);
        return;
    }
    populate(item, listing.entries);
    if (listing.truncated) {
        showTruncated(item, listing);
    }
    item->setExpanded(true);
}

void FileTree::onItemExpanded(QTreeWidgetItem* item)
{
    if (!item || item->childCount() != 1) {
        return;
    }
    if (!item->child(0)->data(0, kPlaceholderRole).toBool()) {
        return;
    }
    m_pendingItem = item;
    m_pendingPath = item->data(0, kPathRole).toString();
    m_scan->scan(m_pendingPath);
}

void FileTree::onItemActivated(QTreeWidgetItem* item, int)
{
    if (!item || item->data(0, kPlaceholderRole).toBool()) {
        return;
    }
    if (!(item->flags() & Qt::ItemIsEnabled)) {
        return;
    }
    const QString path = item->data(0, kPathRole).toString();
    if (QFileInfo(path).isDir()) {
        item->setExpanded(!item->isExpanded());
        return;
    }
    emit fileActivated(path);
}
