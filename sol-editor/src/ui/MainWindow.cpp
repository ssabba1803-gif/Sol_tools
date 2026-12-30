#include "MainWindow.h"
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileInfo>
#include <QFrame>
#include <QLabel>
#include <QLayout>
#include <QMimeData>
#include <QResizeEvent>
#include <QTimer>
#include <QUrl>
#include "FileTree.h"
#include "SessionRestore.h"
#include "TitleBar.h"
#include "WindowFrameNative.h"
#include "WindowResizer.h"
#include "core/Settings.h"
#include "editor/CodeView.h"
MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setAcceptDrops(true);
    setMouseTracking(true);
    setMinimumSize(820, 520);
    setWindowTitle(QStringLiteral("Sol Editor"));
    m_loader = new FileLoadService(this);
    connect(m_loader, &FileLoadService::loaded, this, &MainWindow::onLoaded);
    buildUi();
    new WindowResizer(this);
    new WindowFrameNative(this, { QStringLiteral("titleBar"),
                                  QStringLiteral("windowDragStrip") });
    const QByteArray geom = Settings::geometry();
    if (geom.isEmpty()) {
        resize(1240, 780);
    } else {
        restoreGeometry(geom);
    }
    m_toastTimer = new QTimer(this);
    m_toastTimer->setSingleShot(true);
    connect(m_toastTimer, &QTimer::timeout, this,
            &MainWindow::onToastTimeout);
    m_startupTimer = new QTimer(this);
    m_startupTimer->setSingleShot(true);
    connect(m_startupTimer, &QTimer::timeout, this, [this] {
        m_startupNotified = true;
        emit startupDone();
    });
    applyShortcuts();
    updateWindowTitle();
    initV12();
}
MainWindow::~MainWindow()
{
    delete m_restore;
    m_restore = nullptr;
}
void MainWindow::showEvent(QShowEvent* event)
{
    QMainWindow::showEvent(event);
    positionOverlays();
    if (!m_startupNotified) {
        m_startupTimer->start(60);
    }
}
void MainWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);
    positionToast();
    positionOverlays();
}
void MainWindow::onToggleMaximize()
{
    if (isMaximized()) {
        showNormal();
    } else {
        showMaximized();
    }
}
void MainWindow::changeEvent(QEvent* event)
{
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange) {
        applyMaximizedState(isMaximized());
    }
}
void MainWindow::applyMaximizedState(bool maximized)
{
    QLayout* lay = centralWidget() ? centralWidget()->layout() : nullptr;
    if (lay) {
        const int m = maximized ? 0 : 8;
        lay->setContentsMargins(m, m, m, m);
    }
    m_frame->setStyleSheet(maximized
        ? QStringLiteral("QFrame#windowFrame { border-radius: 0px; }")
        : QString());
    positionOverlays();
}
void MainWindow::closeEvent(QCloseEvent* event)
{
    const int n = tabCount();
    for (int i = 0; i < n; ++i) {
        CodeView* v = viewAt(i);
        if (!maybeSave(v)) {
            event->ignore();
            return;
        }
    }
    Settings::setGeometry(saveGeometry());
    saveSession();
    event->accept();
}
void MainWindow::dragEnterEvent(QDragEnterEvent* event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}
void MainWindow::dropEvent(QDropEvent* event)
{
    const QList<QUrl> urls = event->mimeData()->urls();
    QStringList dirs;
    QStringList files;
    for (const QUrl& url : urls) {
        if (!url.isLocalFile()) {
            continue;
        }
        const QString p = url.toLocalFile();
        if (QFileInfo(p).isDir()) {
            dirs.append(p);
        } else {
            files.append(p);
        }
    }
    const bool diffPair = files.size() >= 2 && dirs.isEmpty();
    if (diffPair) {
        openDiff(files.at(0), files.at(1));
        event->acceptProposedAction();
        return;
    }
    for (const QString& d : dirs) {
        openFolder(d);
    }
    for (const QString& f : files) {
        openFileAsync(f);
    }
    event->acceptProposedAction();
}
