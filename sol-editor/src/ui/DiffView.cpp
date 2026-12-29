#include "DiffView.h"

#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMimeData>
#include <QScrollBar>
#include <QSplitter>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

#include "editor/EditorWidget.h"

DiffView::DiffView(QWidget* parent) : QWidget(parent)
{
    buildUi();
    m_watcher = new QFileSystemWatcher(this);
    connect(m_watcher, &QFileSystemWatcher::fileChanged, this,
            &DiffView::onWatchChanged);
    connect(m_watcher, &QFileSystemWatcher::directoryChanged, this,
            &DiffView::onWatchChanged);
    m_watchTimer = new QTimer(this);
    m_watchTimer->setSingleShot(true);
    connect(m_watchTimer, &QTimer::timeout, this, &DiffView::onWatchTimeout);
    updateHeader();
}

DiffView::~DiffView() = default;

QToolButton* DiffView::button(const QString& name) const
{
    return findChild<QToolButton*>(name);
}

bool DiffView::openPair(const QString& leftPath, const QString& rightPath)
{
    m_leftPath = leftPath;
    m_rightPath = rightPath;
    m_blockIndex = -1;
    reloadFromDisk(false);
    updateWatcher();
    return true;
}

void DiffView::setMode(DiffMode mode)
{
    m_mode = mode;
    updateModeButtons();
    recompute();
}

void DiffView::setIgnoreWs(bool on)
{
    m_ignoreWs = on;
    if (m_wsBtn) {
        const QSignalBlocker block(m_wsBtn);
        m_wsBtn->setChecked(on);
    }
    recompute();
}

void DiffView::setLiveEnabled(bool on)
{
    const bool was = m_live;
    m_live = on;
    if (m_liveBtn) {
        const QSignalBlocker block(m_liveBtn);
        m_liveBtn->setChecked(on);
    }
    if (on && !was) {
        reloadFromDisk(true);
    }
    updateWatcher();
}

void DiffView::updateModeButtons()
{
    if (m_fixedBtn) {
        const QSignalBlocker b1(m_fixedBtn);
        m_fixedBtn->setChecked(m_mode == DiffMode::LineFixed);
    }
    if (m_smartBtn) {
        const QSignalBlocker b2(m_smartBtn);
        m_smartBtn->setChecked(m_mode == DiffMode::Smart);
    }
}

void DiffView::dragEnterEvent(QDragEnterEvent* event)
{
    const bool urls = event->mimeData() && event->mimeData()->hasUrls();
    if (urls) {
        event->acceptProposedAction();
    }
}

void DiffView::dropEvent(QDropEvent* event)
{
    QStringList files;
    const QList<QUrl> urls = event->mimeData()->urls();
    for (const QUrl& url : urls) {
        if (!url.isLocalFile()) {
            continue;
        }
        const QString p = url.toLocalFile();
        if (!QFileInfo(p).isDir()) {
            files.append(p);
        }
    }
    if (!files.isEmpty()) {
        dropFiles(files, int(event->position().x()));
        event->acceptProposedAction();
    }
}

void DiffView::dropFiles(const QStringList& files, int x)
{
    if (files.size() >= 2) {
        openPair(files.at(0), files.at(1));
        return;
    }
    const QString f = files.first();
    const bool toLeft = x < width() / 2;
    if (toLeft) {
        openPair(f, m_rightPath);
        return;
    }
    openPair(m_leftPath, f);
}

void DiffView::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape) {
        emit closed();
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}
