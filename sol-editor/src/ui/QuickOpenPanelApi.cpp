#include <QColor>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>

#include "QuickOpenPanel.h"
#include "core/FileKinds.h"
#include "core/Theme.h"

void QuickOpenPanel::onScanned(const QString& root,
                               const QVector<QuickFile>& files)
{
    if (root != m_root) {
        return;
    }
    m_cachedRoot = root;
    m_files = files;
    m_scanning = false;
    if (isVisible()) {
        applyFilter(m_field->text());
    }
}

void QuickOpenPanel::applyFilter(const QString& query)
{
    if (m_scanning) {
        m_list->clear();
        m_hint->setText(QStringLiteral("파일 목록 준비 중…"));
        return;
    }
    const QVector<QuickMatch> matches = quickFilter(m_files, query, 100);
    m_list->blockSignals(true);
    m_list->clear();
    const QColor dim(QStringLiteral("#8A8A93"));
    for (const QuickMatch& m : matches) {
        const QuickFile& f = m_files.at(m.fileIndex);
        const QString label = f.binary
            ? QStringLiteral("[BIN] ") + f.rel : f.rel;
        auto* item = new QListWidgetItem(label);
        item->setData(Qt::UserRole, f.abs);
        item->setToolTip(f.abs);
        item->setIcon(Theme::fileIcon(false, detectKind(f.abs)));
        if (f.binary) {
            item->setForeground(dim);
        }
        m_list->addItem(item);
    }
    m_list->blockSignals(false);
    if (m_list->count() > 0) {
        m_list->setCurrentRow(0);
    }
    const QString q = query.trimmed();
    if (m_files.isEmpty()) {
        m_hint->setText(QStringLiteral("파일이 없는 폴더입니다."));
        return;
    }
    if (q.isEmpty()) {
        m_hint->setText(QStringLiteral("파일 %1개 · 입력해서 부분 일치 검색")
                            .arg(m_files.size()));
        return;
    }
    if (matches.isEmpty()) {
        m_hint->setText(QStringLiteral("일치하는 파일이 없습니다."));
        return;
    }
    m_hint->setText(QStringLiteral("매치 %1개 (전체 %2개)")
                        .arg(matches.size())
                        .arg(m_files.size()));
}

int QuickOpenPanel::resultCount() const
{
    return m_list ? m_list->count() : 0;
}

QString QuickOpenPanel::pathAt(int row) const
{
    const QListWidgetItem* item = m_list ? m_list->item(row) : nullptr;
    return item ? item->data(Qt::UserRole).toString() : QString();
}

QStringList QuickOpenPanel::resultPaths() const
{
    QStringList out;
    const int n = resultCount();
    for (int i = 0; i < n; ++i) {
        out.append(pathAt(i));
    }
    return out;
}

void QuickOpenPanel::moveSelection(int delta)
{
    const int n = m_list->count();
    if (n <= 0) {
        return;
    }
    const int cur = m_list->currentRow();
    const int next = qBound(0, cur < 0 ? 0 : cur + delta, n - 1);
    m_list->setCurrentRow(next);
}

void QuickOpenPanel::onActivated()
{
    chooseRow(m_list->currentRow());
}

void QuickOpenPanel::onItemDoubleClicked()
{
    chooseRow(m_list->currentRow());
}

void QuickOpenPanel::chooseRow(int row)
{
    const QString path = pathAt(row);
    if (path.isEmpty()) {
        return;
    }
    closePanel();
    emit fileChosen(path);
}
