#include "ui/MainWindow.h"

#include <QFileInfo>
#include <QFutureWatcher>
#include <QtConcurrent>

#include "core/ContextBuilder.h"
#include "core/FolderLogScanner.h"
#include "core/ImagePayload.h"
#include "core/PathDetector.h"
#include "session/ChatSession.h"
#include "ui/ChatView.h"
#include "ui/ImagePayloadUi.h"
#include "ui/InputBar.h"

void MainWindow::syncAttachmentLabels() {
  QStringList labels;
  QList<QIcon> icons;
  for (const PendingContext& p : m_pending) {
    labels.append(p.label);
    icons.append(imagex::chipIcon(p.text));
  }
  m_input->setAttachmentLabels(labels, icons);
}

void MainWindow::addPending(const QString& label, const QString& text) {
  m_pending.append({label, text});
  syncAttachmentLabels();
}

void MainWindow::onAttachmentRemoved(int index) {
  if (index < 0 || index >= m_pending.size()) {
    return;
  }
  m_pending.removeAt(index);
  syncAttachmentLabels();
}

void MainWindow::appendScanResults(const QVector<FolderScanResult>& results,
                                   const QStringList& detected,
                                   QVector<PendingContext>& blocks,
                                   QStringList& chips) {
  for (int i = 0; i < results.size(); ++i) {
    const FolderScanResult& r = results.at(i);
    const QString p = detected.value(i);
    const QFileInfo fi(p);
    if (!fi.exists() || !fi.isDir()) {
      m_chat->addNotice(QStringLiteral("폴더를 찾을 수 없습니다: %1").arg(p));
      continue;
    }
    if (!r.exists) {
      m_chat->addNotice(r.error);
      continue;
    }
    const QString name = QFileInfo(r.folder).fileName();
    if (r.totalHits <= 0) {
      m_chat->addNotice(
          QStringLiteral("로그 에러를 찾지 못했습니다 · %1 (%2개 파일 스캔)")
              .arg(name)
              .arg(r.filesScanned));
      continue;
    }
    m_chat->addLogCard(
        QStringLiteral("로그 자동 발췌 · %1 (%2개 파일, %3건)")
            .arg(name)
            .arg(r.filesWithErrors)
            .arg(r.totalHits),
        r.report, true);
    const QString label =
        QStringLiteral("📁 %1 (%2건)").arg(name).arg(r.totalHits);
    blocks.append({label, r.report});
    chips.append(label);
  }
  updateActivity();
}

void MainWindow::handleSendText(const QString& text) { onSend(text); }

void MainWindow::finishSend(const QString& t,
                            const QVector<PendingContext>& blocks,
                            const QStringList& chips,
                            const QStringList& detected) {
  QVector<ContextBlock> cb;
  QStringList images;
  for (const PendingContext& b : blocks) {
    QString url;
    if (imagex::isImagePending(b.text, &url)) {
      images.append(url);
      continue;
    }
    cb.append({b.label, b.text});
  }
  if (cmd::isMakeRequest(t)) {
    runMakeRequest(t, detected, chips);
    return;
  }
  const QString content = contextx::compose(t, cb, 18000);
  m_session->send(t, content, chips, images);
}

void MainWindow::onSend(const QString& text) {
  const QString t = text.trimmed();
  if (t.isEmpty() && m_pending.isEmpty()) {
    return;
  }
  m_input->clear();
  QVector<PendingContext> blocks = m_pending;
  m_pending.clear();
  syncAttachmentLabels();
  QStringList chips;
  for (const PendingContext& b : blocks) {
    chips.append(b.label);
  }
  const QStringList detected = paths::findFolderPaths(t);
  if (detected.isEmpty()) {
    finishSend(t, blocks, chips, detected);
    return;
  }
  m_chat->showTypingStatus(QStringLiteral("로그 스캔 중…"));
  auto* watcher = new QFutureWatcher<QVector<FolderScanResult>>(this);
  connect(watcher, &QFutureWatcherBase::finished, this,
          [this, watcher, t, blocks, chips, detected]() mutable {
            const QVector<FolderScanResult> results = watcher->result();
            watcher->deleteLater();
            appendScanResults(results, detected, blocks, chips);
            finishSend(t, blocks, chips, detected);
          });
  watcher->setFuture(QtConcurrent::run([detected]() {
    QVector<FolderScanResult> out;
    for (const QString& p : detected) {
      out.append(logx::scanFolder(p));
    }
    return out;
  }));
}
