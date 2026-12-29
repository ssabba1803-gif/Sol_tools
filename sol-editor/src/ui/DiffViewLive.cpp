#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QScrollBar>
#include <QTimer>
#include "DiffView.h"
#include "core/FileKinds.h"
#include "core/TextIo.h"
#include "editor/EditorWidget.h"
namespace {
bool readQuick(const QString& path, QString* text)
{
    text->clear();
    if (path.isEmpty() || !QFileInfo(path).isFile()) {
        return false;
    }
    const RawFile raw = readBytes(path, CancelFlag());
    if (!raw.ok || raw.binary) {
        return false;
    }
    TextEncoding enc = TextEncoding::Utf8;
    *text = decodeText(raw.data, &enc);
    return true;
}
bool loadPane(EditorWidget* pane, const QString& path, QString* textOut)
{
    textOut->clear();
    if (!pane) {
        return false;
    }
    if (path.isEmpty()) {
        pane->setDocumentInfo(QString(), DocKind::Plain);
        pane->setBinaryNotice(QStringLiteral("파일을 여기에 드래그&드롭하세요."));
        return false;
    }
    const RawFile raw = readBytes(path, CancelFlag());
    if (raw.binary || !raw.ok) {
        const QString err = raw.error.isEmpty()
            ? QStringLiteral("파일을 열 수 없습니다: %1").arg(path)
            : raw.error;
        pane->setDocumentInfo(path, detectKind(path));
        pane->setBinaryNotice(err);
        pane->setReadOnly(true);
        return false;
    }
    TextEncoding enc = TextEncoding::Utf8;
    const QString text = decodeText(raw.data, &enc);
    pane->setDocumentInfo(path, detectKind(path));
    pane->setLoadedText(text, raw.crlf, enc);
    pane->setReadOnly(true);
    *textOut = text;
    return true;
}
void restoreVer(EditorWidget* pane, int value)
{
    if (!pane) {
        return;
    }
    QScrollBar* bar = pane->verticalScrollBar();
    bar->setValue(qBound(0, value, bar->maximum()));
}
}  // namespace
void DiffView::reloadFromDisk(bool keepScroll)
{
    int lv = 0;
    int rv = 0;
    if (keepScroll && m_left && m_right) {
        lv = m_left->verticalScrollBar()->value();
        rv = m_right->verticalScrollBar()->value();
    }
    loadPane(m_left, m_leftPath, &m_leftText);
    loadPane(m_right, m_rightPath, &m_rightText);
    recompute();
    if (!keepScroll) {
        return;
    }
    m_syncing = true;
    restoreVer(m_left, lv);
    restoreVer(m_right, rv);
    m_syncing = false;
    QTimer::singleShot(0, this, [this, lv, rv] {
        m_syncing = true;
        restoreVer(m_left, lv);
        restoreVer(m_right, rv);
        m_syncing = false;
    });
}
void DiffView::updateWatcher()
{
    if (!m_watcher) {
        return;
    }
    const QStringList oldFiles = m_watcher->files();
    if (!oldFiles.isEmpty()) {
        m_watcher->removePaths(oldFiles);
    }
    const QStringList oldDirs = m_watcher->directories();
    if (!oldDirs.isEmpty()) {
        m_watcher->removePaths(oldDirs);
    }
    if (!m_live) {
        return;
    }
    const QStringList paths = { m_leftPath, m_rightPath };
    for (const QString& p : paths) {
        if (p.isEmpty()) {
            continue;
        }
        const bool exists = QFileInfo::exists(p);
        if (exists) {
            m_watcher->addPath(p);
        }
        const QString dir = QFileInfo(p).absolutePath();
        const bool dirOk = QFileInfo(dir).isDir()
            && !m_watcher->directories().contains(dir);
        if (dirOk) {
            m_watcher->addPath(dir);
        }
    }
}
void DiffView::onWatchChanged(const QString&)
{
    if (!m_live || !m_watchTimer) {
        return;
    }
    m_watchTimer->start(220);
}
void DiffView::onWatchTimeout()
{
    if (!m_live) {
        return;
    }
    QString lt;
    QString rt;
    const bool lok = readQuick(m_leftPath, &lt);
    const bool rok = readQuick(m_rightPath, &rt);
    const bool leftSame = lok && lt == m_leftText;
    const bool rightSame = rok && rt == m_rightText;
    if (leftSame && rightSame) {
        updateWatcher();
        return;
    }
    reloadFromDisk(true);
    updateWatcher();
}
