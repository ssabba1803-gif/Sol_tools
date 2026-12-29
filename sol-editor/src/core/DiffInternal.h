#pragma once

#include <QPair>
#include <QString>
#include <QStringList>
#include <QVector>

#include "DiffEngine.h"

// Internal helpers shared by the DiffEngine translation units.
namespace DiffInternal {
struct TokenSpan {
    int start = 0;
    int len = 0;
    QString text;
};

QString lineKey(const QString& line, bool ignoreWs);
bool lineEqual(const QString& a, const QString& b, bool ignoreWs);
double lineSimilarity(const QString& a, const QString& b);
QVector<TokenSpan> tokenize(const QString& line);
void wordSpans(const QString& left, const QString& right, bool ignoreWs,
               QVector<DiffSpan>* leftSpans, QVector<DiffSpan>* rightSpans);
QVector<QPair<int, int>> myersMatches(const QStringList& a,
                                      const QStringList& b);
bool myersCapped(const QStringList& a, const QStringList& b,
                 QVector<QPair<int, int>>* out);
QVector<QPair<int, int>> dpMatches(const QStringList& a,
                                   const QStringList& b);
QVector<QPair<int, int>> patienceMatches(const QStringList& a,
                                         const QStringList& b);
DiffRow makeRow(int left, int right, DiffKind kind);
void emitPair(const QStringList& left, int li, const QStringList& right,
              int ri, bool ignoreWs, QVector<DiffRow>* rows);
void alignGreedy(const QStringList& left, int l0, int l1,
                 const QStringList& right, int r0, int r1, bool ignoreWs,
                 QVector<DiffRow>* rows);
void alignBlock(const QStringList& left, int l0, int l1,
                const QStringList& right, int r0, int r1,
                bool ignoreWs, QVector<DiffRow>* rows);
void computeBlocks(DiffResult* out);
}  // namespace DiffInternal
