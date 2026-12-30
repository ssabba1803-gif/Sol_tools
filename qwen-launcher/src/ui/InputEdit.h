#pragma once

#include <QDragEnterEvent>
#include <QDropEvent>
#include <QKeyEvent>
#include <QMimeData>
#include <QPlainTextEdit>
#include <QStringList>
#include <QUrl>
#include <functional>

// Enter = submit, Shift+Enter = newline, file/folder drop = attachment.
class InputEdit : public QPlainTextEdit {
 public:
  explicit InputEdit(QWidget* parent = nullptr) : QPlainTextEdit(parent) {
    setAcceptDrops(true);
  }
  std::function<void()> onSubmit;
  std::function<void(const QStringList&)> onDrop;
  // Returns true when the clipboard image was taken as an attachment.
  std::function<bool()> onPaste;

 protected:
  void keyPressEvent(QKeyEvent* e) override {
    const bool paste = e->key() == Qt::Key_V &&
                       (e->modifiers() & Qt::ControlModifier);
    if (paste && onPaste && onPaste()) {
      e->accept();
      return;
    }
    const bool enter = e->key() == Qt::Key_Return ||
                       e->key() == Qt::Key_Enter;
    if (!enter || (e->modifiers() & Qt::ShiftModifier)) {
      QPlainTextEdit::keyPressEvent(e);
      return;
    }
    e->accept();
    if (onSubmit) {
      onSubmit();
    }
  }
  void dragEnterEvent(QDragEnterEvent* e) override {
    if (e->mimeData()->hasUrls()) {
      e->acceptProposedAction();
      return;
    }
    QPlainTextEdit::dragEnterEvent(e);
  }
  void dropEvent(QDropEvent* e) override {
    if (!e->mimeData()->hasUrls()) {
      QPlainTextEdit::dropEvent(e);
      return;
    }
    QStringList paths;
    const QList<QUrl> urls = e->mimeData()->urls();
    for (const QUrl& u : urls) {
      if (u.isLocalFile()) {
        paths.append(u.toLocalFile());
      }
    }
    e->acceptProposedAction();
    if (onDrop) {
      onDrop(paths);
    }
  }
};
