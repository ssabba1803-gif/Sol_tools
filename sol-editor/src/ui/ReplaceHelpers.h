#pragma once

#include <QString>
#include <QVector>

#include "core/SearchTypes.h"

class CodeView;

int replaceMatches(QString* text, const QVector<MatchPos>& matches,
                   const QString& needle, const QString& repl,
                   Qt::CaseSensitivity cs);
bool replaceInOpenTab(CodeView* view, const QVector<MatchPos>& matches,
                      const QString& needle, const QString& repl,
                      Qt::CaseSensitivity cs, int* done);
bool replaceOnDisk(const QString& path, const QVector<MatchPos>& matches,
                   const QString& needle, const QString& repl,
                   Qt::CaseSensitivity cs, int* done, QString* error);
