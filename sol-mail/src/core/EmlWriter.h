#pragma once

#include <QByteArray>
#include <QVector>

#include "core/MailTypes.h"

// Rebuilds a standard RFC822 .eml that any mail client can open without
// Sol Mail (used by automatic incremental backup).
class EmlWriter {
 public:
  static QByteArray build(const MailDetail& detail,
                          const QVector<QByteArray>& attachmentData);
};
