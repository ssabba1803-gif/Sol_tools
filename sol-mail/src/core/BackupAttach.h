#pragma once

#include <QByteArray>
#include <QString>

#include "core/AttachmentStore.h"
#include "core/MailTypes.h"

namespace backupatt {

// Reads one cached attachment for export and verifies the restored bytes
// against the original size/SHA-256 recorded in the DB. A read error, a
// broken compressed stream or a mismatch fails this mail's export.
bool loadForExport(const AttachmentStore& store, const AttachmentRow& a,
                   QByteArray* out, QString* why);

}  // namespace backupatt
