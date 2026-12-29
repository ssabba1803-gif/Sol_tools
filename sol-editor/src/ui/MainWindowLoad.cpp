#include "MainWindow.h"

#include <QFileInfo>

#include "editor/CodeView.h"
#include "editor/EditorWidget.h"

void MainWindow::loadNextQueued()
{
    if (m_loadQueue.isEmpty()) {
        return;
    }
    const QString path = m_loadQueue.takeFirst();
    showToast(QStringLiteral("여는 중… %1").arg(QFileInfo(path).fileName()));
    m_loader->loadAsync(path);
}

void MainWindow::onLoaded(const LoadedText& result)
{
    if (result.binary || result.decodeError) {
        CodeView* view = createViewForFile(result.path);
        view->editor()->setBinaryNotice(result.error);
        addView(view, QFileInfo(result.path).fileName());
        loadNextQueued();
        return;
    }
    if (!result.ok) {
        showToast(result.error);
        loadNextQueued();
        return;
    }
    const QFileInfo fi(result.path);
    CodeView* view = createViewForFile(result.path);
    view->editor()->setLoadedText(result.text, result.crlf, result.encoding,
                                  result.lineEndings);
    view->editor()->setFileStamp(fi.lastModified().toMSecsSinceEpoch(),
                                 fi.size());
    addView(view, QFileInfo(result.path).fileName());
    loadNextQueued();
}
