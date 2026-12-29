#pragma once

#include <QString>
#include <QStringList>

#include "FolderSearch.h"

bool fsSkipDirName(const QString& name);
QString fsReadScanFile(const QString& path, bool* binary);
void fsCollectFiles(const QString& dir, int depth, QStringList* out,
                    bool* limitHit);
void fsSearchText(const QString& text, const QString& needle,
                  Qt::CaseSensitivity cs, int* total, bool* limitHit,
                  FileMatch* out);
