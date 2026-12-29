#include "ui/HotkeyEdit.h"

#include <QFocusEvent>
#include <QKeyEvent>
#include <QPalette>
#include <QStringList>

namespace {

QString keyToken(int key) {
  if (key >= Qt::Key_F1 && key <= Qt::Key_F24) {
    return QStringLiteral("F%1").arg(int(key - Qt::Key_F1) + 1);
  }
  if (key >= Qt::Key_A && key <= Qt::Key_Z) {
    return QString(QChar(ushort('A' + (key - Qt::Key_A))));
  }
  if (key >= Qt::Key_0 && key <= Qt::Key_9) {
    return QString(QChar(ushort('0' + (key - Qt::Key_0))));
  }
  return QString();
}

bool isModifierKey(int key) {
  return key == Qt::Key_Control || key == Qt::Key_Shift ||
         key == Qt::Key_Alt || key == Qt::Key_Meta ||
         key == Qt::Key_AltGr || key == Qt::Key_CapsLock;
}

}  // namespace

HotkeyEdit::HotkeyEdit(QWidget* parent) : QLineEdit(parent) {
  setReadOnly(true);
  QPalette pal = palette();
  pal.setColor(QPalette::Base, QColor(QStringLiteral("#111118")));
  pal.setColor(QPalette::Window, QColor(QStringLiteral("#111118")));
  pal.setColor(QPalette::Text, QColor(QStringLiteral("#EDEDF5")));
  setPalette(pal);
  setAlignment(Qt::AlignCenter);
  setCursor(Qt::PointingHandCursor);
  setFocusPolicy(Qt::StrongFocus);
  setToolTip(QStringLiteral("클릭한 뒤 새 단축키를 누르세요 (Esc 취소)"));
}

void HotkeyEdit::setSpec(const QString& spec) {
  spec_ = spec;
  capturing_ = false;
  setText(spec.isEmpty() ? QStringLiteral("(없음)") : spec);
}

void HotkeyEdit::beginCapture() {
  if (capturing_) return;
  capturing_ = true;
  setText(QStringLiteral("키를 누르세요…"));
  selectAll();
}

void HotkeyEdit::endCapture() {
  capturing_ = false;
  setText(spec_.isEmpty() ? QStringLiteral("(없음)") : spec_);
  deselect();
}

void HotkeyEdit::focusInEvent(QFocusEvent* event) {
  QLineEdit::focusInEvent(event);
  beginCapture();
}

void HotkeyEdit::focusOutEvent(QFocusEvent* event) {
  QLineEdit::focusOutEvent(event);
  if (capturing_) endCapture();
}

void HotkeyEdit::keyPressEvent(QKeyEvent* event) {
  if (!capturing_) {
    QLineEdit::keyPressEvent(event);
    return;
  }
  const int key = event->key();
  if (key == Qt::Key_Escape) {
    endCapture();
    return;
  }
  if (isModifierKey(key)) return;
  const QString token = keyToken(key);
  if (token.isEmpty()) return;
  const Qt::KeyboardModifiers m = event->modifiers();
  const bool hasMod = (m & (Qt::ControlModifier | Qt::AltModifier |
                            Qt::ShiftModifier | Qt::MetaModifier)) != 0;
  const bool functionKey = key >= Qt::Key_F1 && key <= Qt::Key_F24;
  if (!functionKey && !hasMod) {
    setText(QStringLiteral("보조키(Ctrl/Alt/Shift/Win) 필요"));
    return;
  }
  QStringList parts;
  if (m & Qt::ControlModifier) parts << QStringLiteral("Ctrl");
  if (m & Qt::AltModifier) parts << QStringLiteral("Alt");
  if (m & Qt::ShiftModifier) parts << QStringLiteral("Shift");
  if (m & Qt::MetaModifier) parts << QStringLiteral("Win");
  parts << token;
  const QString spec = parts.join(QLatin1Char('+'));
  endCapture();
  emit captured(spec);
}
