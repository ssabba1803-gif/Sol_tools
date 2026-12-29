#include "TextIo.h"

#include <QFile>
#include <QFileInfo>

namespace {
constexpr qint64 kChunk = 512 * 1024;

bool hasTextBom(const QByteArray& data)
{
    if (data.startsWith("\xEF\xBB\xBF") || data.startsWith("\xFF\xFE")
        || data.startsWith("\xFE\xFF")) {
        return true;
    }
    return false;
}

bool looksBinary(const QByteArray& data)
{
    const int n = qMin(data.size(), 8192);
    for (int i = 0; i < n; ++i) {
        if (data.at(i) == '\0') {
            return true;
        }
    }
    return false;
}

int countCrlf(const QByteArray& data, int n)
{
    int crlf = 0;
    for (int i = 0; i + 1 < n; ++i) {
        if (data.at(i) == '\r' && data.at(i + 1) == '\n') {
            ++crlf;
        }
    }
    return crlf;
}

int countLf(const QByteArray& data, int n)
{
    int lf = 0;
    for (int i = 0; i < n; ++i) {
        if (data.at(i) == '\n') {
            ++lf;
        }
    }
    return lf;
}
}  // namespace

bool isBinaryExtension(const QString& path)
{
    static const char* const ext[] = {
        "pptx", "xlsx", "xlsm", "xls", "docx", "doc", "ppt", "pps", "pdf",
        "hwp", "hwpx", "zip", "tar", "gz", "bz2", "xz", "7z", "rar",
        "png", "jpg", "jpeg", "gif", "bmp", "webp", "ico", "exe", "dll",
        "so", "dylib", "o", "a", "obj", "lib", "bin", "class", "jar",
        "war", "mp3", "mp4", "avi", "mkv", "mov", "wav", "flac", "sqlite",
        "db", "pyc", "wasm", "ttf", "otf", "woff", "woff2", "psd", "ai",
    };
    const QString suffix = QFileInfo(path).suffix().toLower();
    for (const char* e : ext) {
        if (suffix == QLatin1String(e)) {
            return true;
        }
    }
    return false;
}

QString binaryExtensionLabel(const QString& path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix.isEmpty()) {
        return QString();
    }
    return QStringLiteral(".") + suffix;
}

RawFile readBytes(const QString& path, const CancelFlag& cancel)
{
    RawFile out;
    // Reject FIFOs/devices/sockets before open(): open(ReadOnly) on a FIFO
    // would block the loader thread forever.
    const QFileInfo info(path);
    if (info.exists() && !info.isFile()) {
        out.error = QStringLiteral("일반 파일이 아니어서 열 수 없습니다: %1")
                        .arg(path);
        return out;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        out.error = QStringLiteral("파일을 열 수 없습니다: %1 (%2)")
                        .arg(path, file.errorString());
        return out;
    }
    out.bytes = file.size();
    if (out.bytes > kMaxFileBytes) {
        out.error = QStringLiteral(
            "파일이 너무 커서 열 수 없습니다 (32MB 초과): %1").arg(path);
        return out;
    }
    if (isBinaryExtension(path)) {
        out.binary = true;
        out.error = QStringLiteral(
            "바이너리 파일(%1)은 텍스트로 표시할 수 없어요.")
            .arg(binaryExtensionLabel(path));
        return out;
    }
    out.data.reserve(int(qMin(out.bytes, kMaxFileBytes)));
    while (true) {
        if (cancel && cancel->load()) {
            out.canceled = true;
            return out;
        }
        const qint64 room = kMaxFileBytes + 1 - out.data.size();
        const qint64 want = qMin(kChunk, qMax<qint64>(1, room));
        const QByteArray chunk = file.read(want);
        if (chunk.isEmpty()) {
            break;
        }
        out.data.append(chunk);
        if (out.data.size() > kMaxFileBytes) {
            out.error = QStringLiteral(
                "파일이 너무 커서 열 수 없습니다 (32MB 초과): %1").arg(path);
            return out;
        }
    }
    if (file.error() != QFileDevice::NoError) {
        out.error = QStringLiteral("파일을 읽는 중 오류: %1")
                        .arg(file.errorString());
        return out;
    }
    if (!hasTextBom(out.data) && looksBinary(out.data)) {
        out.binary = true;
        out.error = QStringLiteral(
            "바이너리 파일은 텍스트로 표시할 수 없어요.");
        return out;
    }
    const int n = out.data.size();
    out.crlf = countCrlf(out.data, n) > countLf(out.data, n) / 2;
    out.ok = true;
    return out;
}
