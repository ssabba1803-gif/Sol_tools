#include "MainWindow.h"

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QTextDocument>

#include "core/FileKinds.h"
#include "core/TextIo.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"

namespace {
bool confirmEncodingLoss(QWidget* parent, const QString& text,
                         EditorWidget* ed)
{
    QString detail;
    if (textEncodesLosslessly(text, ed->isCrlf(), ed->encoding(), &detail)) {
        return true;
    }
    const auto ans = QMessageBox::warning(
        parent, QStringLiteral("인코딩 손실"),
        QStringLiteral("%1\nUTF-8로 전환해 저장할까요? "
                       "(취소하면 저장하지 않습니다)").arg(detail),
        QMessageBox::Save | QMessageBox::Cancel, QMessageBox::Cancel);
    if (ans != QMessageBox::Save) {
        return false;
    }
    ed->setEncoding(TextEncoding::Utf8);
    return true;
}

bool confirmExternalChange(QWidget* parent, const QString& path,
                           EditorWidget* ed)
{
    if (ed->fileMtimeMs() < 0) {
        return true;
    }
    const QFileInfo fi(path);
    const bool missing = !fi.exists();
    const qint64 mt = fi.lastModified().toMSecsSinceEpoch();
    const bool changed = missing || mt != ed->fileMtimeMs()
        || fi.size() != ed->fileSize();
    if (!changed) {
        return true;
    }
    const auto ans = QMessageBox::warning(
        parent, QStringLiteral("외부에서 변경된 파일"),
        QStringLiteral("‘%1’ 파일이 연 뒤 다른 프로그램에서 변경되거나 "
                       "삭제되었습니다.\n그래도 저장하면 외부 변경 내용을 "
                       "덮어씁니다. 계속할까요?").arg(fi.fileName()),
        QMessageBox::Save | QMessageBox::Cancel, QMessageBox::Cancel);
    return ans == QMessageBox::Save;
}
}  // namespace

bool MainWindow::saveView(CodeView* view)
{
    if (!view) {
        return false;
    }
    EditorWidget* ed = view->editor();
    if (ed->isBinary()) {
        showToast(QStringLiteral("바이너리/오류 파일은 저장할 수 없어요."));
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
    const QString text = ed->toPlainText();
    if (!confirmEncodingLoss(this, text, ed)) {
        return false;
    }
    if (!untitled && !confirmExternalChange(this, path, ed)) {
        return false;
    }
    if (untitled) {
        ed->setFilePath(path);
        ed->setDocumentInfo(path, detectKind(path));
        updateTabTitle(view);
    }
    QString error;
    const bool ok = writeTextFile(path, text, ed->isCrlf(), ed->encoding(),
                                  &error, &ed->lineEndings());
    if (!ok) {
        QMessageBox::warning(this, QStringLiteral("저장 실패"), error);
        return false;
    }
    const QFileInfo after(path);
    ed->setFileStamp(after.lastModified().toMSecsSinceEpoch(), after.size());
    ed->document()->setModified(false);
    updateTabTitle(view);
    updateWindowTitle();
    showToast(QStringLiteral("저장 완료: %1")
                  .arg(QFileInfo(path).fileName()));
    return true;
}
