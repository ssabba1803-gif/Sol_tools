#include "GlobalSearchPanel.h"

#include <QDir>
#include <QFileInfo>
#include <QPushButton>
#include <QLabel>
#include <QTimer>
#include <QTreeWidget>

namespace {
constexpr int kRolePath = Qt::UserRole;
constexpr int kRoleLine = Qt::UserRole + 1;
constexpr int kRoleCol = Qt::UserRole + 2;
constexpr int kRoleLen = Qt::UserRole + 3;
}  // namespace

void GlobalSearchPanel::rebuildTree()
{
    m_tree->clear();
    int fileIndex = 0;
    for (const FileMatch& fm : m_outcome.files) {
        auto* fileItem = new QTreeWidgetItem(m_tree);
        fileItem->setText(0, QDir(m_root).relativeFilePath(fm.path));
        fileItem->setToolTip(0, fm.path);
        fileItem->setData(0, kRolePath, fm.path);
        fileItem->setText(1, QString::number(fm.matches.size()));
        fileItem->setTextAlignment(1, Qt::AlignRight | Qt::AlignVCenter);
        if (m_replaceMode) {
            fileItem->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled
                               | Qt::ItemIsUserCheckable);
            fileItem->setCheckState(0, Qt::Checked);
        } else {
            fileItem->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
        }
        const int shown = qMin(5, int(fm.matches.size()));
        for (int i = 0; i < shown; ++i) {
            auto* child = new QTreeWidgetItem(fileItem);
            child->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
            const QString text = QStringLiteral("줄 %1:%2  %3")
                                     .arg(fm.lines.value(i))
                                     .arg(fm.cols.value(i) + 1)
                                     .arg(fm.previews.value(i));
            child->setText(0, text);
            child->setData(0, kRolePath, fm.path);
            child->setData(0, kRoleLine, fm.lines.value(i));
            child->setData(0, kRoleCol, fm.cols.value(i));
            child->setData(0, kRoleLen, fm.matches.at(i).len);
        }
        if (fm.matches.size() > shown) {
            auto* more = new QTreeWidgetItem(fileItem);
            more->setFlags(Qt::ItemIsEnabled);
            more->setText(0, QStringLiteral("… 외 %1곳")
                                 .arg(fm.matches.size() - shown));
        }
        if (fileIndex < 25) {
            fileItem->setExpanded(true);
        }
        ++fileIndex;
    }
}

QStringList GlobalSearchPanel::checkedPaths() const
{
    QStringList paths;
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        QTreeWidgetItem* item = m_tree->topLevelItem(i);
        if (item && item->checkState(0) == Qt::Checked) {
            paths.append(item->data(0, kRolePath).toString());
        }
    }
    return paths;
}

void GlobalSearchPanel::onItemClicked(QTreeWidgetItem* item, int)
{
    if (!item || !item->parent()) {
        return;
    }
    const QString path = item->data(0, kRolePath).toString();
    const int line = item->data(0, kRoleLine).toInt();
    const int col = item->data(0, kRoleCol).toInt();
    const int len = item->data(0, kRoleLen).toInt();
    if (!path.isEmpty()) {
        emit jumpRequested(path, line, col, len);
    }
}

void GlobalSearchPanel::onReplaceClicked()
{
    const QStringList paths = checkedPaths();
    if (paths.isEmpty()) {
        m_status->setText(QStringLiteral("바꿀 파일을 선택하세요."));
        return;
    }
    if (needle().isEmpty()) {
        return;
    }
    emit replaceRequested(paths);
}

void GlobalSearchPanel::onCloseClicked()
{
    closePanel();
}

void GlobalSearchPanel::applyReplacementDone(int filesWritten,
                                             int tabsEdited, int failed)
{
    QString msg = QStringLiteral("파일 %1개 저장 · 열린 탭 %2개 적용")
                      .arg(filesWritten)
                      .arg(tabsEdited);
    if (failed > 0) {
        msg += QStringLiteral(" · 실패 %1개").arg(failed);
    }
    if (tabsEdited > 0) {
        msg += QStringLiteral(" (열린 탭은 Ctrl+S 저장, Ctrl+Z 원복)");
    }
    m_status->setText(msg);
    m_status->setToolTip(msg);
    QTimer::singleShot(900, this, [this] {
        if (isVisible()) {
            startSearch();
        }
    });
}
