#pragma once

#include <QString>
#include <QStringList>

namespace smokeutil {

extern QStringList g_qtWarnings;

void installHandler();
void writeFile(const QString& path, const QByteArray& data);
qint64 prepareSamples(const QString& emlFolder);
qint64 seedDatabase(const QString& dataDir, const QString& emlFolder,
                    const QString& backupDir, qint64 now);

}  // namespace smokeutil
