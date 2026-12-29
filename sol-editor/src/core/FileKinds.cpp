#include "FileKinds.h"

#include <QFileInfo>
#include <QStringList>

namespace {
bool isMakefileName(const QString& lowerName)
{
    if (lowerName.endsWith(QLatin1String(".mk"))) {
        return true;
    }
    return lowerName == QLatin1String("makefile")
        || lowerName == QLatin1String("gnumakefile")
        || lowerName == QLatin1String("bsdmakefile");
}
}  // namespace

DocKind detectKind(const QString& pathOrName)
{
    const QFileInfo info(pathOrName);
    const QString base = info.fileName().toLower();
    if (isMakefileName(base)) {
        return DocKind::Makefile;
    }
    const QString ext = info.suffix().toLower();
    if (ext == QLatin1String("v") || ext == QLatin1String("sv")
        || ext == QLatin1String("vh") || ext == QLatin1String("svh")) {
        return DocKind::Verilog;
    }
    if (ext == QLatin1String("md") || ext == QLatin1String("markdown")) {
        return DocKind::Markdown;
    }
    return DocKind::Plain;
}

QString kindLabel(DocKind kind)
{
    switch (kind) {
    case DocKind::Verilog: return QStringLiteral("Verilog");
    case DocKind::Makefile: return QStringLiteral("Makefile");
    case DocKind::Markdown: return QStringLiteral("Markdown");
    case DocKind::Plain: break;
    }
    return QStringLiteral("Text");
}

QString fileDialogFilter()
{
    QStringList parts;
    parts << QStringLiteral("지원 파일 (*.v *.sv *.vh *.svh Makefile "
                            "makefile *.mk *.md *.txt *.log *.f *.sdc *.xdc)");
    parts << QStringLiteral("Verilog/SystemVerilog (*.v *.sv *.vh *.svh)");
    parts << QStringLiteral("Makefile (Makefile makefile *.mk)");
    parts << QStringLiteral("Markdown (*.md *.markdown)");
    parts << QStringLiteral("모든 파일 (*)");
    return parts.join(QStringLiteral(";;"));
}
