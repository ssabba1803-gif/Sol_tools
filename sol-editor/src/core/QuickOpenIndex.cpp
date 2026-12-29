#include "QuickOpenIndex.h"

#include <QDir>
#include <QFileInfo>
#include <QStringList>
#include <algorithm>

#include "TextIo.h"

namespace {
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

void walk(const QString& root, const QString& dir, int depth,
          QVector<QuickFile>* out, const CancelFlag& cancel)
{
    const bool stop = depth > 32 || out->size() >= kMaxQuickFiles
        || (cancel && cancel->load());
    if (stop) {
        return;
    }
    QDir d(dir);
    const QFileInfoList entries = d.entryInfoList(
        QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks,
        QDir::NoSort);
    for (const QFileInfo& fi : entries) {
        const bool full = out->size() >= kMaxQuickFiles;
        const bool canceled = cancel && cancel->load();
        if (full || canceled) {
            return;
        }
        const QString name = fi.fileName();
        const bool skip = fi.isDir() && skipDir(name);
        if (skip) {
            continue;
        }
        if (fi.isDir()) {
            walk(root, fi.absoluteFilePath(), depth + 1, out, cancel);
            continue;
        }
        QuickFile q;
        q.abs = fi.absoluteFilePath();
        q.rel = QDir(root).relativeFilePath(q.abs);
        q.binary = isBinaryExtension(q.abs);
        out->append(q);
    }
}
}  // namespace

QString quickBaseName(const QString& rel)
{
    const int idx = int(rel.lastIndexOf(QLatin1Char('/')));
    return idx < 0 ? rel : rel.mid(idx + 1);
}

QVector<QuickFile> scanQuickFiles(const QString& root,
                                  const CancelFlag& cancel)
{
    QVector<QuickFile> out;
    walk(root, root, 0, &out, cancel);
    std::sort(out.begin(), out.end(), [](const QuickFile& a,
                                         const QuickFile& b) {
        return a.rel.compare(b.rel, Qt::CaseInsensitive) < 0;
    });
    return out;
}
