#include "MainWindow.h"

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QMessageBox>
#include <QSplitter>

#include "FileTree.h"
#include "core/FileKinds.h"
#include "core/Settings.h"
#include "core/TextIo.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"

void MainWindow::onOpenFolderClicked()
{
    QString dir = Settings::lastFolder();
    if (dir.isEmpty() || !QFileInfo::exists(dir)) {
        dir = QDir::homePath();
    }
    const QString chosen = QFileDialog::getExistingDirectory(
        this, QStringLiteral("폴더 열기"), dir);
    if (!chosen.isEmpty()) {
        openFolder(chosen);
    }
}

void MainWindow::openFolder(const QString& path)
{
    const QFileInfo fi(path);
    if (!fi.isDir()) {
        return;
    }
    const QString abs = fi.absoluteFilePath();
    const QString name = fi.fileName().isEmpty() ? abs : fi.fileName();
    m_folderLabel->setText(name);
    m_folderLabel->setToolTip(abs);
    m_tree->setRootFolder(abs);
    Settings::setLastFolder(abs);
    startProjectIndex(abs);
    if (!m_sideBar->isVisible()) {
        m_sideBar->setVisible(true);
        const int w = qMax(180, width() / 5);
        m_splitter->setSizes({ w, qMax(300, width() - w) });
    }
}

void MainWindow::onOpenFileClicked()
{
    QString dir = Settings::lastFolder();
    if (dir.isEmpty() || !QFileInfo::exists(dir)) {
        dir = QDir::homePath();
    }
    const QStringList files = QFileDialog::getOpenFileNames(
        this, QStringLiteral("파일 열기"), dir, fileDialogFilter());
    for (const QString& f : files) {
        openFileAsync(f);
    }
}

void MainWindow::onTreeFileActivated(const QString& path)
{
    openFileAsync(path);
}

bool MainWindow::saveView(CodeView* view)
{
    if (!view) {
        return false;
    }
    EditorWidget* ed = view->editor();
    if (ed->isBinary()) {
        showToast(QStringLiteral("바이너리 파일은 저장할 수 없어요."));
        return false;
    }
    const bool untitled = ed->filePath().isEmpty();
    QString path = ed->filePath();
    if (untitled) {
        path = QFileDialog::getSaveFileName(
            this, QStringLiteral("저장"), QString(), fileDialogFilter());
    }
    if (path.isEmpty()) {
        return false;
    }
    if (untitled) {
        ed->setFilePath(path);
        ed->setDocumentInfo(path, detectKind(path));
        updateTabTitle(view);
    }
    QString error;
    const bool ok = writeTextFile(path, ed->toPlainText(), ed->isCrlf(),
                                  ed->encoding(), &error);
    if (!ok) {
        QMessageBox::warning(this, QStringLiteral("저장 실패"), error);
        return false;
    }
    ed->document()->setModified(false);
    updateTabTitle(view);
    updateWindowTitle();
    showToast(QStringLiteral("저장 완료: %1")
                  .arg(QFileInfo(path).fileName()));
    return true;
}
