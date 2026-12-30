#pragma once

#include <QString>
#include <QStringList>

bool rtlIsWordChar(QChar c);
QString rtlReadWord(const QString& s, int pos, int* end);
bool rtlIsPortKw(const QString& w);
bool rtlIsDeclKw(const QString& w);
bool rtlIsReservedWord(const QString& w);
int rtlFindAssignEq(const QString& s);
bool rtlParseConnect(const QString& body, QStringList* f);
bool rtlParsePort(const QString& body, int end, QStringList* f);
bool rtlParseDecl(const QString& body, int end, QStringList* f);
bool rtlParseAssign(const QString& body, QStringList* f);
bool rtlParseInstance(const QString& body, QStringList* f);
bool rtlSplitComment(const QString& line, bool* inBlock, int* commentAt,
                     bool* sawBlock);
// Leading indent for input/output/inout declarations and instance headers.
QString rtlFixedIndent();
