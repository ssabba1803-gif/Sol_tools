#include "ui/MailListColors.h"

MailRowColors mailRowColors(bool read, bool selected) {
  MailRowColors c;
  if (selected) {
    c.sender = QColor(QStringLiteral("#FFFFFF"));
    c.subject = QColor(QStringLiteral("#F5F3FF"));
    c.time = QColor(QStringLiteral("#C4BFE0"));
    c.summary = QColor(QStringLiteral("#BCB8D6"));
    c.boldSender = true;
    return c;
  }
  if (read) {
    c.sender = QColor(QStringLiteral("#9A9AAE"));
    c.subject = QColor(QStringLiteral("#8E8EA2"));
    c.time = QColor(QStringLiteral("#7C7C92"));
    c.summary = QColor(QStringLiteral("#7A7A8E"));
    c.boldSender = false;
    return c;
  }
  c.sender = QColor(QStringLiteral("#ECECF2"));
  c.subject = QColor(QStringLiteral("#DEDEE8"));
  c.time = QColor(QStringLiteral("#A2A2B8"));
  c.summary = QColor(QStringLiteral("#A0A0B6"));
  c.boldSender = true;
  return c;
}
