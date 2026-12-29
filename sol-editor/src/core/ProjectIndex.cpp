#include "ProjectIndex.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStringList>
#include <algorithm>

namespace {
constexpr int kMaxProjectFiles = 4000;
constexpr qint64 kMaxTotalBytes = 48 * 1024 * 1024;
constexpr qint64 kMaxOneFile = 4 * 1024 * 1024;

bool skipDir(const QString& name)
{
    static const QStringList skipped = {
        QStringLiteral("build"), QStringLiteral("build-rel"),
        QStringLiteral("dist"), QStringLiteral("node_modules"),
        QStringLiteral("__pycache__"), QStringLiteral("obj_dir"),
        QStringLiteral("venv"), QStringLiteral("CMakeFiles"),
    };
    return name.startsWith(QLatin1Char('.')) || skipped.contains(name);
}

bool isVerilogFile(const QString& path)
{
    const QString ext = QFileInfo(path).suffix().toLower();
    return ext == QLatin1String("v") || ext == QLatin1String("sv")
        || ext == QLatin1String("vh") || ext == QLatin1String("svh");
}

void collectFiles(const QString& dir, int depth, QStringList* out,
                  const CancelFlag& cancel)
{
    const bool stop = depth > 32 || out->size() >= kMaxProjectFiles
        || (cancel && cancel->load());
    if (stop) {
        return;
    }
    QDir d(dir);
    const QFileInfoList entries = d.entryInfoList(
        QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks,
        QDir::NoSort);
    for (const QFileInfo& fi : entries) {
        if (out->size() >= kMaxProjectFiles) {
            return;
        }
        const QString name = fi.fileName();
        const bool skip = fi.isDir() && skipDir(name);
        if (skip) {
            continue;
        }
        if (fi.isDir()) {
            collectFiles(fi.absoluteFilePath(), depth + 1, out, cancel);
            continue;
        }
        if (isVerilogFile(name)) {
            out->append(fi.absoluteFilePath());
        }
    }
}

void addFileSymbols(const QString& path, const QString& text,
                    ProjectIndex* idx)
{
    const QVector<SymbolDecl> syms = VerilogDecl::collect(text);
    for (const SymbolDecl& d : syms) {
        if (d.name.isEmpty()) {
            continue;
        }
        if (!idx->defs.contains(d.name)) {
            IndexedDef p;
            p.path = path;
            p.line = d.line;
            p.col = d.col;
            p.len = d.len;
            idx->defs.insert(d.name, p);
        }
        if (d.kind == QLatin1String("module")
            && !idx->moduleTexts.contains(d.name)) {
            idx->moduleTexts.insert(d.name, text);
        }
    }
}
}  // namespace

std::shared_ptr<ProjectIndex> scanProject(const QString& root,
                                          const CancelFlag& cancel)
{
    auto idx = std::make_shared<ProjectIndex>();
    QStringList files;
    collectFiles(root, 0, &files, cancel);
    std::sort(files.begin(), files.end());
    qint64 totalBytes = 0;
    for (const QString& path : files) {
        const bool stop = (cancel && cancel->load())
            || totalBytes >= kMaxTotalBytes;
        if (stop) {
            idx->limited = true;
            break;
        }
        const QFileInfo fi(path);
        if (fi.size() > kMaxOneFile) {
            idx->limited = true;
            continue;
        }
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) {
            continue;
        }
        const QByteArray data = f.readAll();
        totalBytes += data.size();
        const QString text = QString::fromUtf8(data);
        addFileSymbols(path, text, idx.get());
        idx->files += 1;
    }
    return idx;
}
