#include "GlobalSearchPanel.h"

#include <QCheckBox>
#include <QDir>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>
#include <QTreeWidget>

void GlobalSearchPanel::open(const QString& rootDir, bool withReplace,
                             const QString& seed)
{
    m_root = rootDir;
    m_replaceMode = withReplace;
    m_title->setText(withReplace ? QStringLiteral("폴더 전체 바꾸기")
                                 : QStringLiteral("폴더 전체 찾기"));
    m_rootLabel->setText(
        QStringLiteral("검색 폴더: %1").arg(QDir::toNativeSeparators(rootDir)));
    m_rootLabel->setToolTip(rootDir);
    m_replace->setVisible(withReplace);
    m_replaceBtn->setVisible(withReplace);
    if (!seed.isEmpty()) {
        m_search->blockSignals(true);
        m_search->setText(seed);
        m_search->blockSignals(false);
    }
    m_outcome = FolderSearchOutcome();
    m_tree->clear();
    show();
    raise();
    centerOnParent();
    m_search->setFocus();
    m_search->selectAll();
    if (!seed.isEmpty()) {
        startSearch();
        return;
    }
    updateStatus();
}

void GlobalSearchPanel::centerOnParent()
{
    QWidget* p = parentWidget();
    if (!p) {
        return;
    }
    adjustSize();
    move(qMax(0, (p->width() - width()) / 2),
         qMax(0, (p->height() - height()) / 3));
}

void GlobalSearchPanel::closePanel()
{
    m_debounce->stop();
    m_service->cancel();
    hide();
    emit closed();
}

void GlobalSearchPanel::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape) {
        closePanel();
        return;
    }
    QFrame::keyPressEvent(event);
}

void GlobalSearchPanel::onQueryChanged()
{
    if (m_search->text().isEmpty()) {
        m_debounce->stop();
        m_service->cancel();
        ++m_reqId;
        m_searching = false;
        m_outcome = FolderSearchOutcome();
        m_tree->clear();
        updateStatus();
        return;
    }
    m_debounce->start();
}

void GlobalSearchPanel::startSearch()
{
    const QString text = needle();
    if (text.isEmpty() || m_root.isEmpty()) {
        return;
    }
    m_debounce->stop();
    ++m_reqId;
    m_searching = true;
    m_tree->clear();
    updateStatus();
    m_service->search(m_root, text, caseSensitive(), m_reqId);
}

void GlobalSearchPanel::onFound(const FolderSearchOutcome& outcome)
{
    if (outcome.requestId != m_reqId) {
        return;
    }
    m_searching = false;
    m_outcome = outcome;
    rebuildTree();
    updateStatus();
}

void GlobalSearchPanel::updateStatus()
{
    if (m_searching) {
        m_status->setText(QStringLiteral("검색 중…"));
        return;
    }
    if (!m_outcome.error.isEmpty()) {
        m_status->setText(m_outcome.error);
        return;
    }
    if (needle().isEmpty()) {
        m_status->setText(QStringLiteral("찾을 내용을 입력하세요."));
        return;
    }
    QString s = QStringLiteral("파일 %1곳 · 일치 %2곳 · 검사 %3개")
                    .arg(m_outcome.files.size())
                    .arg(m_outcome.totalMatches)
                    .arg(m_outcome.scannedFiles);
    if (m_outcome.skippedFiles > 0) {
        s += QStringLiteral(" · 건너뜀 %1개").arg(m_outcome.skippedFiles);
    }
    if (m_outcome.fileLimitHit) {
        s += QStringLiteral(
            "\n폴더 파일 1,500개 초과 — 앞 1,500개만 검색했어요.");
    }
    if (m_outcome.matchLimitHit) {
        s += QStringLiteral(
            "\n일치 20,000개 초과 — 앞 20,000개만 표시했어요.");
    }
    m_status->setText(s);
    m_status->setToolTip(s);
}
