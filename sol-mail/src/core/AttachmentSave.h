#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

#include "core/MailTypes.h"

// v1.4 "전체 저장": copy a mail's real attachments (inline cid: body images
// excluded) into a folder such as the Windows Downloads folder. Existing
// files are never overwritten — "name (1).ext" style numbering is used.
namespace attachsave {

struct SaveResult {
  int saved = 0;
  int failed = 0;
  QStringList files;
  QString error;
};

// Returns dir/name, or dir/"name (N).ext" when that path already exists.
QString uniqueFilePath(const QString& dir, const QString& name);

// Saves every visible attachment row from root into destDir. Compressed
// blobs are decompressed back to the original file name. Creates destDir.
SaveResult saveAll(const QVector<AttachmentRow>& rows, const QString& root,
                   const QString& destDir, const QString& bodyHtml);

}  // namespace attachsave
