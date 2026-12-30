#include "core/SmartExcerpt.h"

#include <QFile>
#include <QIODevice>

#include "core/LogExtractor.h"
#include "core/TextDecode.h"

namespace attachx {

namespace {

constexpr int kMaxHitChars = 200;
constexpr qint64 kScanCap = 32LL * 1024 * 1024;

void setErr(QString* error, const QString& msg) {
    if (error) {
        *error = msg;
    }
}

bool keywordLine(const QString& text) {
    if (logx::isErrorLine(text)) {
        return true;
    }
    const QString up = text.toUpper();
    return up.contains(QLatin1String("ERROR")) ||
           up.contains(QLatin1String("FAIL")) ||
           up.contains(QLatin1String("WARN"));
}

bool collectLine(const QString& raw, int maxLines, QStringList* hits) {
    const QString text = raw.trimmed();
    if (text.isEmpty()) {
        return hits->size() < maxLines;
    }
    if (!keywordLine(text)) {
        return hits->size() < maxLines;
    }
    if (hits->size() < maxLines) {
        hits->append(text.left(kMaxHitChars));
    }
    return hits->size() < maxLines;
}

}  // namespace

QString humanBytes(qint64 bytes) {
    if (bytes < 1024) return QStringLiteral("%1 B").arg(bytes);
    if (bytes < 1024 * 1024) return QStringLiteral("%1 KB").arg(bytes / 1024.0,
                                                                 0, 'f', 1);
    return QStringLiteral("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
}

QStringList scanKeywordLines(QIODevice& dev, qint64 start, qint64 length,
                             int maxLines, qint64 maxScanBytes) {
    QStringList hits;
    if (maxLines <= 0 || length <= 0 || !dev.seek(start)) {
        return hits;
    }
    const qint64 limit = qMin(length, qMin(maxScanBytes, kScanCap));
    QByteArray pending;
    qint64 done = 0;
    bool more = true;
    while (done < limit && more) {
        const QByteArray chunk = dev.read(qMin<qint64>(65536, limit - done));
        if (chunk.isEmpty()) {
            break;
        }
        done += chunk.size();
        pending += chunk;
        int nl = int(pending.indexOf('\n'));
        while (nl >= 0 && more) {
            const QByteArray line = pending.left(nl);
            pending.remove(0, nl + 1);
            more = collectLine(textx::decodeBytes(line), maxLines, &hits);
            nl = int(pending.indexOf('\n'));
        }
    }
    if (more && !pending.isEmpty()) {
        collectLine(textx::decodeBytes(pending), maxLines, &hits);
    }
    return hits;
}

QString buildSmartExcerpt(const QByteArray& head, const QByteArray& tail,
                          const QStringList& hits, qint64 totalBytes) {
    QString text;
    text += QStringLiteral("===== 앞 %1B =====\n").arg(head.size());
    text += textx::decodeBytes(head).trimmed() + QLatin1Char('\n');
    const qint64 mid = qMax<qint64>(0, totalBytes - head.size() - tail.size());
    if (hits.isEmpty()) {
        text += QStringLiteral(
            "\n... 중간 생략 (%1 · ERROR/FAIL/WARN 없음) ...\n\n")
                    .arg(humanBytes(mid));
    } else {
        text += QStringLiteral("\n... 중간 생략 (%1) · 에러 키워드 %2줄 ...\n")
                    .arg(humanBytes(mid))
                    .arg(hits.size());
        for (const QString& h : hits) {
            text += h + QLatin1Char('\n');
        }
        text += QLatin1Char('\n');
    }
    text += QStringLiteral("===== 뒤 %1B =====\n").arg(tail.size());
    text += textx::decodeBytes(tail).trimmed() + QLatin1Char('\n');
    return text;
}

SmartExcerpt excerptFile(const QString& path, QString* error) {
    SmartExcerpt out;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        setErr(error, QStringLiteral("파일을 열 수 없습니다: ") + path);
        return out;
    }
    const qint64 total = f.size();
    out.totalBytes = total;
    if (total > kMaxFileBytes) {
        setErr(error, QStringLiteral("파일이 50MB를 넘습니다: ") + path);
        return out;
    }
    const QByteArray headRaw = f.read(kEdgeBytes);
    const int headCut = int(headRaw.lastIndexOf('\n'));
    const QByteArray head =
        headCut >= 0 ? headRaw.left(headCut + 1) : headRaw;
    const qint64 tailStart = qMax<qint64>(0, total - kEdgeBytes);
    f.seek(tailStart);
    const QByteArray tailRaw = f.read(kEdgeBytes);
    const int tailCut = int(tailRaw.indexOf('\n'));
    const QByteArray tail =
        tailCut >= 0 ? tailRaw.mid(tailCut + 1) : tailRaw;
    const qint64 midLen = qMax<qint64>(0, tailStart - head.size());
    const QStringList hits =
        scanKeywordLines(f, head.size(), midLen, 15, kScanCap);
    out.text = buildSmartExcerpt(head, tail, hits, total);
    out.ok = true;
    out.excerpted = true;
    return out;
}

QString chipLabel(const QString& name, qint64 bytes, bool excerpted) {
    if (excerpted) {
        return QStringLiteral("📄 %1 (원본 %2 · 핵심 구간 발췌)")
            .arg(name, humanBytes(bytes));
    }
    return QStringLiteral("📄 %1 (%2)").arg(name, humanBytes(bytes));
}

}  // namespace attachx
