#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>

class QIODevice;

struct SmartExcerpt {
    bool ok = false;
    bool excerpted = false;
    qint64 totalBytes = 0;
    QString text;
};

// Smart excerpt for large plain-text attachments: instead of refusing files
// over 2MB, keep the first 6,000B + last 6,000B and up to 15 ERROR/FAIL/WARN
// lines from the middle, with an explicit omission notice.
namespace attachx {

constexpr qint64 kInlineBytes = 12000;                // read whole below this
constexpr qint64 kEdgeBytes = 6000;                   // head/tail window
constexpr qint64 kMaxFileBytes = 50LL * 1024 * 1024;  // hard cap

QString humanBytes(qint64 bytes);

// Streams the middle region (start, length) and collects up to maxLines
// error-keyword lines, scanning at most maxScanBytes.
QStringList scanKeywordLines(QIODevice& dev, qint64 start, qint64 length,
                             int maxLines, qint64 maxScanBytes);

// Composes the excerpt: head + omission note + keyword lines + tail.
QString buildSmartExcerpt(const QByteArray& head, const QByteArray& tail,
                          const QStringList& hits, qint64 totalBytes);

// Reads a large text file (<= 50 MB) into a smart excerpt.
SmartExcerpt excerptFile(const QString& path, QString* error);

// "📄 name (원본 X MB · 핵심 구간 발췌)" or "📄 name (size)".
QString chipLabel(const QString& name, qint64 bytes, bool excerpted);

}  // namespace attachx
