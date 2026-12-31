#pragma once

#include <QColor>

// Text colors for one mail row: read mails sit one step darker/quieter than
// unread ones so the inbox shows at a glance what is still new.
struct MailRowColors {
  QColor sender;
  QColor subject;
  QColor time;
  QColor summary;
  bool boldSender = true;
};

MailRowColors mailRowColors(bool read, bool selected);
