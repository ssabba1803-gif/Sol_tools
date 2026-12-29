#include "ui/MainWindow.h"

#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QtConcurrent>

#include "core/ContextBuilder.h"
#include "core/FolderLogScanner.h"
#include "core/LogExtractor.h"
#include "core/TextDecode.h"
#include "ui/ChatView.h"

namespace {

QString humanSize(qint64 bytes) {
  if (bytes < 1024) {
    return QStringLiteral("%1 B").arg(bytes);
  }
  if (bytes < 1024 * 1024) {
    return QStringLiteral("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
  }
  return QStringLiteral("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
}

}  // namespace

void MainWindow::onAttach() {
  const QStringList files = QFileDialog::getOpenFileNames(
      this, QStringLiteral("파일 첨부"), QString(),
      QStringLiteral("로그/모든 파일 (*.log *.rpt *.jou *.txt *.*)"));
  for (const QString& f : files) {
    attachPath(f);
  }
}

void MainWindow::onFilesDropped(const QStringList& paths) {
  for (const QString& p : paths) {
    attachPath(p);
  }
}

void MainWindow::attachLogFile(const QString& path) {
  m_chat->showTypingStatus(QStringLiteral("로그 추출 중…"));
  auto* watcher = new QFutureWatcher<LogExcerpt>(this);
  connect(watcher, &QFutureWatcherBase::finished, this,
          [this, watcher, path]() {
            const LogExcerpt ex = watcher->result();
            watcher->deleteLater();
            const QString name = logx::shortName(path);
            if (ex.hits > 0) {
              m_chat->addLogCard(
                  QStringLiteral("로그 자동 발췌 · %1 (%2건)")
                      .arg(name)
                      .arg(ex.hits),
                  ex.text, true);
              addPending(
                  QStringLiteral("📄 %1 (%2건)").arg(name).arg(ex.hits),
                  ex.text);
              updateActivity();
              return;
            }
            addPending(QStringLiteral("📄 %1 (에러 0건)").arg(name),
                       QStringLiteral("에러 없음"));
            updateActivity();
          });
  watcher->setFuture(QtConcurrent::run([path]() {
    return logx::extractFile(path);
  }));
}

void MainWindow::attachPath(const QString& path) {
  const QFileInfo fi(path);
  if (!fi.exists()) {
    m_chat->addNotice(
        QStringLiteral("파일/폴더를 찾을 수 없습니다: %1").arg(path));
    return;
  }
  if (fi.isDir()) {
    scanAndAttachFolder(path);
    return;
  }
  if (contextx::isLogFileName(path)) {
    attachLogFile(path);
    return;
  }
  if (fi.size() > 2 * 1024 * 1024) {
    m_chat->addNotice(QStringLiteral(
        "파일이 너무 큽니다(2MB 초과) — 로그면 .log 확장자로 드롭하세요: %1")
                          .arg(fi.fileName()));
    return;
  }
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) {
    m_chat->addNotice(QStringLiteral("파일을 읽을 수 없습니다: %1").arg(path));
    return;
  }
  const QString text = textx::decodeBytes(f.read(8000));
  addPending(
      QStringLiteral("📄 %1 (%2)").arg(fi.fileName(), humanSize(fi.size())),
      text);
}

void MainWindow::scanAndAttachFolder(const QString& path) {
  m_chat->showTypingStatus(QStringLiteral("로그 스캔 중…"));
  auto* watcher = new QFutureWatcher<FolderScanResult>(this);
  connect(watcher, &QFutureWatcherBase::finished, this,
          [this, watcher]() {
            const FolderScanResult r = watcher->result();
            watcher->deleteLater();
            appendAttachedFolder(r);
          });
  watcher->setFuture(QtConcurrent::run([path]() {
    return logx::scanFolder(path);
  }));
}

void MainWindow::appendAttachedFolder(const FolderScanResult& r) {
  if (!r.exists) {
    m_chat->addNotice(r.error);
    updateActivity();
    return;
  }
  const QString name = QFileInfo(r.folder).fileName();
  if (r.totalHits > 0) {
    m_chat->addLogCard(
        QStringLiteral("로그 자동 발췌 · %1 (%2개 파일, %3건)")
            .arg(name)
            .arg(r.filesWithErrors)
            .arg(r.totalHits),
        r.report, true);
    addPending(QStringLiteral("📁 %1 (%2건)").arg(name).arg(r.totalHits),
               r.report);
    updateActivity();
    return;
  }
  m_chat->addNotice(
      QStringLiteral("로그 에러를 찾지 못했습니다 · %1 (%2개 파일 스캔)")
          .arg(name)
          .arg(r.filesScanned));
  addPending(QStringLiteral("📁 %1 (에러 0건)").arg(name),
             QStringLiteral("에러 없음"));
  updateActivity();
}
