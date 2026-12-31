#include "ui/MailListColors.h"

MailRowColors mailRowColors(bool read, bool selected) {
  MailRowColors c;
  if (selected) {
    c.sender = QColor(QStringLiteral("#FFFFFF"));
    c.subject = QColor(QStringLiteral("#F5F3FF"));
    c.time = QColor(QStringLiteral("#B9B4D8"));
    c.summary = QColor(QStringLiteral("#B4B0CC"));
    c.boldSender = true;
    return c;
  }
  if (read) {
    c.sender = QColor(QStringLiteral("#9A9AAA"));
    c.subject = QColor(QStringLiteral("#8C8C9E"));
    c.time = QColor(QStringLiteral("#6C6C7C"));
    c.summary = QColor(QStringLiteral("#6B6B7A"));
    c.boldSender = false;
    return c;
  }
  c.sender = QColor(QStringLiteral("#E4E4EE"));
  c.subject = QColor(QStringLiteral("#D9D9E6"));
  c.time = QColor(QStringLiteral("#8A8A9C"));
  c.summary = QColor(QStringLiteral("#8E8EA2"));
  c.boldSender = true;
  return c;
}

