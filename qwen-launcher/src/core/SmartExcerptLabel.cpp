#include "core/SmartExcerpt.h"

namespace attachx {

QString humanBytes(qint64 bytes) {
    if (bytes < 1024) {
        return QStringLiteral("%1 B").arg(bytes);
    }
    if (bytes < 1024 * 1024) {
        return QStringLiteral("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    }
    return QStringLiteral("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
}

QString chipLabel(const QString& name, qint64 bytes, bool excerpted) {
    if (excerpted) {
        return QStringLiteral("📄 %1 (원본 %2 · 핵심 구간 발췌)")
            .arg(name, humanBytes(bytes));
    }
    return QStringLiteral("📄 %1 (%2)").arg(name, humanBytes(bytes));
}

}  // namespace attachx
