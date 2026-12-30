#include "RtlAlignParse.h"

#include "RtlAlignInternal.h"

bool rtlSplitComment(const QString& line, bool* inBlock, int* commentAt,
                     bool* sawBlock)
{
    bool block = *inBlock;
    bool str = false;
    bool saw = block;
    int at = -1;
    const int n = line.size();
    for (int i = 0; i < n; ++i) {
        const QChar c = line.at(i);
        if (block) {
            const bool close = c == QLatin1Char('*') && i + 1 < n
                && line.at(i + 1) == QLatin1Char('/');
            i += close ? 1 : 0;
            block = !close;
            continue;
        }
        if (str) {
            const bool esc = c == QLatin1Char('\\');
            const bool close = c == QLatin1Char('"');
            i += esc ? 1 : 0;
            str = !close;
            continue;
        }
        const bool hasNext = i + 1 < n;
        if (c == QLatin1Char('"')) {
            str = true;
            continue;
        }
        if (c == QLatin1Char('/') && hasNext
            && line.at(i + 1) == QLatin1Char('/')) {
            at = i;
            break;
        }
        if (c == QLatin1Char('/') && hasNext
            && line.at(i + 1) == QLatin1Char('*')) {
            saw = true;
            block = true;
            ++i;
        }
    }
    *inBlock = block;
    *commentAt = at;
    *sawBlock = saw;
    return at >= 0;
}

RtlLine parseRtlLine(const QString& line, bool* inBlock)
{
    RtlLine out;
    out.original = line;
    int commentAt = -1;
    bool sawBlock = false;
    const bool hasComment =
        rtlSplitComment(line, inBlock, &commentAt, &sawBlock);
    int indentLen = 0;
    while (indentLen < line.size()
           && (line.at(indentLen) == QLatin1Char(' ')
               || line.at(indentLen) == QLatin1Char('\t'))) {
        ++indentLen;
    }
    out.indent = line.left(indentLen);
    const int codeEnd = hasComment ? commentAt : line.size();
    out.code = line.left(codeEnd);
    while (out.code.endsWith(QLatin1Char(' '))) {
        out.code.chop(1);
    }
    if (hasComment) {
        out.comment = line.mid(commentAt);
        while (out.comment.endsWith(QLatin1Char(' '))) {
            out.comment.chop(1);
        }
    }
    if (sawBlock) {
        return out;
    }
    out.commentSafe = !out.comment.isEmpty() && codeEnd > indentLen;
    const QString body = line.mid(indentLen, codeEnd - indentLen).trimmed();
    if (body.isEmpty() || body.startsWith(QLatin1Char('`'))) {
        return out;
    }
    if (body.startsWith(QLatin1Char('.'))) {
        out.safe = rtlParseConnect(body, &out.fields);
        out.kind = RtlKind::Connect;
        return out;
    }
    int end = 0;
    const QString first = rtlReadWord(body, 0, &end);
    if (rtlIsPortKw(first)) {
        out.safe = rtlParsePort(body, end, &out.fields);
        out.kind = RtlKind::Port;
        return out;
    }
    if (rtlIsDeclKw(first)) {
        out.safe = rtlParseDecl(body, end, &out.fields);
        out.kind = RtlKind::Decl;
        return out;
    }
    if (first == QLatin1String("assign")) {
        out.safe = rtlParseAssign(body, &out.fields);
        out.kind = RtlKind::Assign;
        return out;
    }
    out.safe = rtlParseInstance(body, &out.fields);
    out.kind = out.safe ? RtlKind::Instance : RtlKind::Other;
    return out;
}

QString finalRtlLine(const RtlLine& line)
{
    if (line.structured && line.comment.isEmpty()) {
        return line.code;
    }
    if (line.structured) {
        const QString gap = line.commentPadded ? QString()
                                               : QStringLiteral(" ");
        return line.code + gap + line.comment;
    }
    if (line.commentPadded) {
        return line.code + line.comment;
    }
    return line.original;
}
