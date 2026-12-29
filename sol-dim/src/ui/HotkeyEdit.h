#pragma once

#include <QLineEdit>

// Click/focus then press a key combo; emits captured("Ctrl+Alt+D" etc.).
// Escape cancels. Modifier-only presses are ignored while capturing.
class HotkeyEdit : public QLineEdit {
  Q_OBJECT
 public:
  explicit HotkeyEdit(QWidget* parent = nullptr);
  void setSpec(const QString& spec);
  QString spec() const { return spec_; }
  bool isCapturing() const { return capturing_; }

 signals:
  void captured(const QString& spec);

 protected:
  void focusInEvent(QFocusEvent* event) override;
  void focusOutEvent(QFocusEvent* event) override;
  void keyPressEvent(QKeyEvent* event) override;

 private:
  void beginCapture();
  void endCapture();
  QString spec_;
  bool capturing_ = false;
};
