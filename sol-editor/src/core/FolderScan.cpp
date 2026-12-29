#include "FolderScan.h"

#include <QDir>
#include <QFileInfo>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>

namespace {
constexpr int kMaxEntries = 1500;

bool skipDirName(const QString& name)
{
    return name == QLatin1String("node_modules")
        || name == QLatin1String("__pycache__");
}
}  // namespace

DirListing scanDirSync(const QString& dirPath, const CancelFlag& cancel)
{
    DirListing out;
    out.path = dirPath;
    QDir dir(dirPath);
    if (!dir.exists()) {
        out.error = QStringLiteral("폴더를 열 수 없습니다: %1").arg(dirPath);
        return out;
    }
    if (cancel && cancel->load()) {
        out.canceled = true;
        return out;
    }
    const QFileInfoList infos = dir.entryInfoList(
        QDir::AllEntries | QDir::NoDotAndDotDot, QDir::NoSort);
    for (const QFileInfo& fi : infos) {
        const QString name = fi.fileName();
        if (name.startsWith(QLatin1Char('.'))) {
            continue;
        }
        const bool isDir = fi.isDir();
        if (isDir && skipDirName(name)) {
            continue;
        }
        ++out.totalCount;
        if (out.entries.size() >= kMaxEntries) {
            out.truncated = true;
            continue;
        }
        out.entries.append({ name, fi.absoluteFilePath(), isDir });
    }
    std::sort(out.entries.begin(), out.entries.end(),
              [](const DirEntryInfo& a, const DirEntryInfo& b) {
                  if (a.isDir != b.isDir) {
                      return a.isDir;
                  }
                  return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
              });
    out.ok = true;
    return out;
}

FolderScanService::FolderScanService(QObject* parent) : QObject(parent)
{
    connect(&m_watcher, &QFutureWatcher<DirListing>::finished, this,
            &FolderScanService::onFinished);
}

FolderScanService::~FolderScanService()
{
    cancelAndWait();
}

void FolderScanService::cancelAndWait()
{
    if (m_cancel) {
        m_cancel->store(true);
    }
    if (m_watcher.isRunning()) {
        m_watcher.waitForFinished();
    }
}

void FolderScanService::scan(const QString& dirPath)
{
    if (m_cancel) {
        m_cancel->store(true);
    }
    m_cancel = makeCancelFlag();
    CancelFlag cancel = m_cancel;
    const QFuture<DirListing> future = QtConcurrent::run(
        [dirPath, cancel]() { return scanDirSync(dirPath, cancel); });
    m_watcher.setFuture(future);
}

void FolderScanService::onFinished()
{
    const DirListing listing = m_watcher.result();
    if (listing.canceled) {
        return;
    }
    emit scanned(listing);
}
