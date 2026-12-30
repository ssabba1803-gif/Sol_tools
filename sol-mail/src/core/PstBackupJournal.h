#pragma once

#include <QSet>
#include <QString>
#include <QStringList>

#include "core/PstTypes.h"

// Sidecar journal next to the .pst file recording copied mail keys
// (EntryID / Message-ID + received time) so a re-run skips them.
namespace pstbackup::journal {

struct Journal {
  QSet<QString> keys;
  QStringList lines;
};

QString pathFor(const QString& pstPath);
Journal load(const QString& path);
bool save(const QString& path, const QStringList& lines);
QString lineFor(const MailRef& m);

}  // namespace pstbackup::journal
