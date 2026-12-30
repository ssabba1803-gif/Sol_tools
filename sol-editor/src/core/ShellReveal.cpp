#include "core/ShellReveal.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QUrl>

bool revealInFileManager(const QString& path) {
    const QFileInfo fi(path);
    if (!fi.exists()) {
        return false;
    }
    if (fi.isDir()) {
        return QDesktopServices::openUrl(QUrl::fromLocalFile(
            fi.absoluteFilePath()));
    }
#ifdef Q_OS_WIN
    const QString native = QDir::toNativeSeparators(fi.absoluteFilePath());
    return QProcess::startDetached(QStringLiteral("explorer.exe"),
                                   { QStringLiteral("/select,") + native });
#else
    return QDesktopServices::openUrl(
        QUrl::fromLocalFile(fi.absolutePath()));
#endif
}
