#include "FolderSearch.h"

#include <QFile>
#include <QFileInfo>

#include "FolderSearchInternal.h"
#include "TextIo.h"

namespace {
constexpr qint64 kMaxScanBytes = 8 * 1024 * 1024;

bool looksBinaryData(const QByteArray& data)
{
    const int n = qMin(data.size(), 8192);
    for (int i = 0; i < n; ++i) {
        if (data.at(i) == '\0') {
            return true;
        }
    }
    return false;
}

void advanceLines(const QString& text, int from, int to, int* line,
                  int* lineStart)
{
    for (int i = from; i < to && i < text.size(); ++i) {
        if (text.at(i) == QLatin1Char('\n')) {
            ++(*line);
            *lineStart = i + 1;
        }
    }
}

QString previewAt(const QString& text, int lineStart, int idx)
{
    int lineEnd = text.indexOf(QLatin1Char('\n'), idx);
    if (lineEnd < 0) {
        lineEnd = text.size();
    }
    QString line = text.mid(lineStart, lineEnd - lineStart).trimmed();
    if (line.size() > 100) {
        line = line.left(100) + QStringLiteral("…");
    }
    return line;
}
}  // namespace

bool fsSkipDirName(const QString& name)
{
    return name == QLatin1String("node_modules")
        || name == QLatin1String("__pycache__")
        || name == QLatin1String("build");
}

QString fsReadScanFile(const QString& path, bool* binary)
{
    *binary = false;
    const QFileInfo info(path);
    if (info.size() > kMaxScanBytes || isBinaryExtension(path)) {
        *binary = true;
        return QString();
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *binary = true;
        return QString();
    }
    const QByteArray data = file.read(kMaxScanBytes + 1);
    if (data.size() > kMaxScanBytes || looksBinaryData(data)) {
        *binary = true;
        return QString();
    }
    TextEncoding enc = TextEncoding::Utf8;
    return decodeText(data, &enc);
}

void fsSearchText(const QString& text, const QString& needle,
                  Qt::CaseSensitivity cs, int* total, bool* limitHit,
                  FileMatch* out)
{
    int from = 0;
    int scanPos = 0;
    int line = 1;
    int lineStart = 0;
    while (from <= text.size() - needle.size()) {
        if (*total >= kMaxFolderMatches) {
            *limitHit = true;
            return;
        }
        const int idx = text.indexOf(needle, from, cs);
        if (idx < 0) {
            return;
        }
        advanceLines(text, scanPos, idx, &line, &lineStart);
        out->matches.append({ idx, int(needle.size()) });
        out->lines.append(line);
        out->cols.append(idx - lineStart);
        if (out->matches.size() <= 5) {
            out->previews.append(previewAt(text, lineStart, idx));
        }
        ++(*total);
        const int matchEnd = idx + int(needle.size());
        advanceLines(text, idx, matchEnd, &line, &lineStart);
        scanPos = matchEnd;
        from = matchEnd;
    }
}
