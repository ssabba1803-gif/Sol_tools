#include "FileTree.h"

QTreeWidgetItem* FileTree::makeNotice(const QString& text)
{
    auto* item = new QTreeWidgetItem();
    item->setText(0, text);
    item->setFlags(Qt::NoItemFlags);
    item->setForeground(0, QColor(QStringLiteral("#8A8A93")));
    item->setToolTip(0, text);
    return item;
}

void FileTree::showTruncated(QTreeWidgetItem* parent,
                             const DirListing& listing)
{
    const int hidden = qMax(0, listing.totalCount - listing.entries.size());
    const QString text = QStringLiteral(
        "… 1,500개 제한으로 %1개 더 있음 (전체 %2개)")
        .arg(hidden).arg(listing.totalCount);
    QTreeWidgetItem* note = makeNotice(text);
    if (parent) {
        parent->addChild(note);
        return;
    }
    addTopLevelItem(note);
}

void FileTree::handleRootListing(const DirListing& listing)
{
    clear();
    if (!listing.ok) {
        const QString msg = listing.error.isEmpty()
            ? QStringLiteral("폴더를 열 수 없습니다.")
            : listing.error;
        addTopLevelItem(makeNotice(msg));
        return;
    }
    populate(nullptr, listing.entries);
    if (listing.truncated) {
        showTruncated(nullptr, listing);
    }
}
