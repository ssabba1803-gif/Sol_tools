#pragma once

#include <QString>
#include <QStringList>

enum class RtlKind { Other, Port, Decl, Connect, Assign, Instance };

struct RtlLine {
    QString original;
    QString indent;
    QString code;
    QString comment;
    QStringList fields;
    RtlKind kind = RtlKind::Other;
    bool safe = false;
    bool commentSafe = false;
    bool structured = false;
    bool commentPadded = false;
};

RtlLine parseRtlLine(const QString& line, bool* inBlock);
QString finalRtlLine(const RtlLine& line);
