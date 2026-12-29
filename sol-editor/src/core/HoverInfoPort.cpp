#include <QRegularExpression>
#include <QSet>

#include "HoverInfoHelp.h"

namespace {
bool portNameAt(const QString& line, int col, QString* name)
{
    static const QRegularExpression re(
        QStringLiteral("\\.([A-Za-z_]\\w*)\\s*\\("));
    auto it = re.globalMatch(line);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        const int s = int(m.capturedStart());
        const int e = int(m.capturedEnd());
        const bool inside = col >= s && col <= e;
        if (!inside) {
            continue;
        }
        *name = m.captured(1);
        return true;
    }
    return false;
}

bool isNonInstanceWord(const QString& w)
{
    static const QSet<QString> words = {
        QStringLiteral("module"), QStringLiteral("endmodule"),
        QStringLiteral("input"), QStringLiteral("output"),
        QStringLiteral("inout"), QStringLiteral("wire"),
        QStringLiteral("reg"), QStringLiteral("logic"),
        QStringLiteral("if"), QStringLiteral("else"),
        QStringLiteral("always"), QStringLiteral("initial"),
        QStringLiteral("assign"), QStringLiteral("begin"),
        QStringLiteral("end"), QStringLiteral("case"),
        QStringLiteral("endcase"), QStringLiteral("for"),
        QStringLiteral("while"), QStringLiteral("function"),
        QStringLiteral("endfunction"), QStringLiteral("task"),
        QStringLiteral("endtask"), QStringLiteral("generate"),
        QStringLiteral("endgenerate"), QStringLiteral("parameter"),
        QStringLiteral("localparam"), QStringLiteral("typedef"),
        QStringLiteral("return"), QStringLiteral("posedge"),
        QStringLiteral("negedge"), QStringLiteral("default"),
        QStringLiteral("unique"), QStringLiteral("priority"),
    };
    return words.contains(w);
}

int backToInstance(const QString& text, int line)
{
    static const QRegularExpression re(QStringLiteral(
        "^\\s*([A-Za-z_]\\w*)\\s+(?:#\\s*\\(.*\\)\\s*)?"
        "([A-Za-z_]\\w*)\\s*\\(\\s*$"));
    for (int back = 1; back <= 200; ++back) {
        const int ln = line - back;
        if (ln < 0) {
            break;
        }
        const QString l = HoverHelp::lineOf(text, ln);
        const bool skip = l.contains(QLatin1Char('='))
            || l.contains(QLatin1Char(';'));
        if (skip) {
            continue;
        }
        const QRegularExpressionMatch m = re.match(l);
        const bool usable = m.hasMatch() && !isNonInstanceWord(m.captured(1));
        if (usable) {
            return ln;
        }
    }
    return -1;
}

QString instanceTypeAt(const QString& text, int line)
{
    const int ln = backToInstance(text, line);
    if (ln < 0) {
        return QString();
    }
    static const QRegularExpression re(QStringLiteral(
        "^\\s*([A-Za-z_]\\w*)\\s+(?:#\\s*\\(.*\\)\\s*)?"
        "([A-Za-z_]\\w*)\\s*\\(\\s*$"));
    const QRegularExpressionMatch m = re.match(HoverHelp::lineOf(text, ln));
    return m.hasMatch() ? m.captured(1) : QString();
}

QString portLine(const PortDecl& p)
{
    QString l = p.direction;
    if (!p.net.isEmpty()) {
        l += QLatin1Char(' ') + p.net;
    }
    const QString range =
        p.range.isEmpty() ? QStringLiteral("[0:0]") : p.range;
    l += QLatin1Char(' ') + range + QLatin1Char(' ') + p.name;
    return l;
}
}  // namespace

bool HoverHelp::portTip(const QString& text, const QString& lineText,
                        int line, int col,
                        const QHash<QString, QString>& modules,
                        HoverTip* tip)
{
    QString portName;
    if (!portNameAt(lineText, col, &portName)) {
        return false;
    }
    const QString type = instanceTypeAt(text, line);
    if (type.isEmpty()) {
        return false;
    }
    const QString mapped = modules.value(type);
    const bool haveMod = !mapped.isEmpty();
    const DeclPos md = haveMod ? DeclPos()
                               : VerilogDecl::findModuleDefinition(text, type);
    const bool modOk = haveMod || md.ok();
    if (!modOk) {
        return false;
    }
    const QString modText = haveMod ? mapped : text;
    const QVector<PortDecl> ports =
        VerilogDecl::collectPorts(modText, type);
    for (const PortDecl& p : ports) {
        if (p.name != portName) {
            continue;
        }
        tip->valid = true;
        tip->title = QStringLiteral(".%1 (%2)").arg(portName, type);
        tip->lines.clear();
        tip->lines << portLine(p);
        return true;
    }
    return false;
}
