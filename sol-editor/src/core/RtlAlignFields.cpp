#include "RtlAlignInternal.h"

bool rtlIsWordChar(QChar c)
{
    return c.isLetterOrNumber() || c == QLatin1Char('_')
        || c == QLatin1Char('$');
}

QString rtlReadWord(const QString& s, int pos, int* end)
{
    int i = pos;
    while (i < s.size() && rtlIsWordChar(s.at(i))) {
        ++i;
    }
    *end = i;
    return s.mid(pos, i - pos);
}

bool rtlIsPortKw(const QString& w)
{
    return w == QLatin1String("input") || w == QLatin1String("output")
        || w == QLatin1String("inout");
}

static bool rtlIsTypeWord(const QString& w)
{
    static const char* const words[] = {
        "wire", "reg", "logic", "bit", "byte", "int", "integer", "signed",
        "unsigned", "var",
    };
    for (const char* t : words) {
        if (w == QLatin1String(t)) {
            return true;
        }
    }
    return false;
}

bool rtlIsDeclKw(const QString& w)
{
    return w == QLatin1String("wire") || w == QLatin1String("reg")
        || w == QLatin1String("logic");
}

int rtlFindAssignEq(const QString& s)
{
    bool str = false;
    for (int i = 0; i < s.size(); ++i) {
        const QChar c = s.at(i);
        if (str) {
            const bool esc = c == QLatin1Char('\\');
            const bool close = c == QLatin1Char('"');
            i += esc ? 1 : 0;
            str = !close;
            continue;
        }
        if (c == QLatin1Char('"')) {
            str = true;
            continue;
        }
        if (c == QLatin1Char('=')) {
            return i;
        }
    }
    return -1;
}

bool rtlParseConnect(const QString& body, QStringList* f)
{
    if (!body.startsWith(QLatin1Char('.'))) {
        return false;
    }
    QString text = body;
    QString comma;
    if (text.endsWith(QLatin1Char(','))) {
        comma = QStringLiteral(",");
        text.chop(1);
        text = text.trimmed();
    }
    const int open = text.indexOf(QLatin1Char('('));
    if (open <= 1 || !text.endsWith(QLatin1Char(')'))) {
        return false;
    }
    const QString port = text.mid(1, open - 1).trimmed();
    if (port.isEmpty()) {
        return false;
    }
    for (int i = 0; i < port.size(); ++i) {
        if (!rtlIsWordChar(port.at(i))) {
            return false;
        }
    }
    const QString inner =
        text.mid(open + 1, text.size() - open - 2).trimmed();
    *f = { QStringLiteral(".") + port,
           QStringLiteral("(") + inner + QStringLiteral(")") + comma };
    return true;
}

bool rtlPortConsumeType(QString* rest, QString* type)
{
    while (!rest->isEmpty() && !rest->startsWith(QLatin1Char('['))) {
        int we = 0;
        const QString word = rtlReadWord(*rest, 0, &we);
        if (!rtlIsTypeWord(word)) {
            return true;
        }
        *type += (type->isEmpty() ? QString() : QStringLiteral(" ")) + word;
        *rest = rest->mid(we).trimmed();
    }
    return true;
}
