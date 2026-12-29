#include "FolderSearch.h"

#include <QDir>
#include <QFileInfo>

#include "FolderSearchInternal.h"

void fsCollectFiles(const QString& dir, int depth, QStringList* out,
                    bool* limitHit)
{
    if (depth > 24 || *limitHit) {
        return;
    }
    QDir d(dir);
    const QFileInfoList infos = d.entryInfoList(
        QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot, QDir::NoSort);
    for (const QFileInfo& fi : infos) {
        if (*limitHit) {
            return;
        }
        const QString name = fi.fileName();
        if (name.startsWith(QLatin1Char('.')) || fi.isSymLink()) {
            continue;
        }
        if (fi.isDir() && fsSkipDirName(name)) {
            continue;
        }
        if (fi.isDir()) {
            fsCollectFiles(fi.absoluteFilePath(), depth + 1, out, limitHit);
            continue;
        }
        if (out->size() >= kMaxFolderFiles) {
            *limitHit = true;
            return;
        }
        out->append(fi.absoluteFilePath());
    }
}

FolderSearchOutcome searchFolderSync(const QString& root,
                                     const QString& needle,
                                     bool caseSensitive,
                                     const CancelFlag& cancel)
{
    FolderSearchOutcome out;
    out.root = root;
    if (needle.isEmpty()) {
        return out;
    }
    QDir dir(root);
    if (!dir.exists()) {
        out.error = QStringLiteral("검색할 폴더를 열 수 없습니다: %1")
                        .arg(root);
        return out;
    }
    QStringList files;
    fsCollectFiles(dir.absolutePath(), 0, &files, &out.fileLimitHit);
    const Qt::CaseSensitivity cs =
        caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive;
    for (const QString& path : files) {
        if (cancel && cancel->load()) {
            out.canceled = true;
            return out;
        }
        bool binary = false;
        const QString text = fsReadScanFile(path, &binary);
        if (binary) {
            ++out.skippedFiles;
            continue;
        }
        ++out.scannedFiles;
        FileMatch fm;
        fm.path = path;
        fsSearchText(text, needle, cs, &out.totalMatches, &out.matchLimitHit,
                     &fm);
        if (fm.matches.isEmpty()) {
            continue;
        }
        out.files.append(fm);
        if (out.matchLimitHit) {
            break;
        }
    }
    return out;
}
