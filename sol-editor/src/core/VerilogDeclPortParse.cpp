#include "VerilogDeclPortParse.h"

using VerilogDeclInternal::VTok;

namespace {
int skipBracket(const QVector<VTok>& t, int j)
{
    int d = 0;
    int k = j;
    while (k < t.size()) {
        const QString& s = t.at(k).text;
        if (s == QLatin1String("[")) {
            ++d;
        }
        if (s == QLatin1String("]")) {
            --d;
        }
        ++k;
        if (d == 0) {
            break;
        }
    }
    return k;
}

int takeRange(const QVector<VTok>& t, int j, const QString& clean,
              bool allow, QString* range, bool* taken)
{
    const int k = skipBracket(t, j);
    const bool canTake = allow && !*taken && k > j + 1;
    if (!canTake) {
        return k;
    }
    const int stCol = t.at(j).col;
    const int endCol = t.at(k - 1).col + 1;
    *range = clean.mid(stCol, endCol - stCol).trimmed();
    *taken = true;
    return k;
}

void parsePortDecl(const QVector<VTok>& t, int kw, const QString& clean,
                   QVector<PortDecl>* out)
{
    const QString dir = t.at(kw).text;
    QString net;
    QString range;
    bool rangeTaken = false;
    int depth = 0;
    int j = kw + 1;
    while (j < t.size()) {
        const QString& s = t.at(j).text;
        const bool opener = s == QLatin1String("(") || s == QLatin1String("{");
        const bool closer = s == QLatin1String(")") || s == QLatin1String("}");
        const bool nextDir = s == QLatin1String("input")
            || s == QLatin1String("output") || s == QLatin1String("inout");
        if (s == QLatin1String(";") || s == QLatin1String("=") || nextDir) {
            break;
        }
        if (closer && depth == 0) {
            break;
        }
        if (opener) {
            ++depth;
            ++j;
            continue;
        }
        if (closer) {
            --depth;
            ++j;
            continue;
        }
        if (s == QLatin1String("[")) {
            j = takeRange(t, j, clean, depth == 0, &range, &rangeTaken);
            continue;
        }
        if (s == QLatin1String("]")) {
            ++j;
            continue;
        }
        const bool ident = t.at(j).ident;
        const bool typeWord = ident && VerilogDeclInternal::isTypeWord(s);
        const bool takeNet = typeWord && net.isEmpty()
            && VerilogDeclInternal::isNetWord(s);
        if (takeNet) {
            net = s;
        }
        if (ident && !typeWord) {
            PortDecl p;
            p.direction = dir;
            p.net = net;
            p.range = range;
            p.name = s;
            out->append(p);
        }
        ++j;
    }
}
}  // namespace

void VerilogDeclPortParse::parsePorts(const QVector<VTok>& t,
                                      const QString& clean,
                                      QVector<PortDecl>* out)
{
    for (int i = 0; i < t.size(); ++i) {
        const bool kw = t.at(i).ident
            && VerilogDeclInternal::atStmtStart(t, i);
        if (!kw) {
            continue;
        }
        const QString& s = t.at(i).text;
        const bool port = s == QLatin1String("input")
            || s == QLatin1String("output") || s == QLatin1String("inout");
        if (port) {
            parsePortDecl(t, i, clean, out);
        }
    }
}
