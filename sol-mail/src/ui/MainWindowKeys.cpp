#include <QDateTime>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMessageBox>

#include "core/MailSourceFactory.h"
#include "ui/MailListView.h"
#include "ui/MainWindow.h"

namespace {

const QString kDeleted = QStringLiteral("Deleted");

bool isDeletedFolder(const QString& folder) {
  return folder.compare(kDeleted, Qt::CaseInsensitive) == 0;
}

}  // namespace

// F5: refresh the list and sync (.eml re-import / Classic Outlook COM sync).
void MainWindow::refreshNow() {
  const QString kind = m_settings.sourceKind.trimmed().toLower();
  if (kind == QStringLiteral("eml")) {
    initialImport();
  }
  refreshSidebar();
  reloadList();
  if (isServerSyncKind(kind)) {
    syncFromServerAsync(m_settings);
    return;
  }
  setStatus(QStringLiteral("새로고침 완료 — %1통")
                .arg(m_list->selectableCount()));
}

// Outlook-style keys that QListWidget does not handle by itself: Ctrl+F
// (search box), F5 (refresh/sync), Ctrl+Q (읽음) and Ctrl+U (안 읽음).
void MainWindow::keyPressEvent(QKeyEvent* e) {
  const int key = e->key();
  const bool ctrl = (e->modifiers() & Qt::ControlModifier) != 0;
  if (ctrl && key == Qt::Key_F) {
    m_search->setFocus();
    m_search->selectAll();
    return;
  }
  if (key == Qt::Key_F5) {
    refreshNow();
    return;
  }
  if (ctrl && key == Qt::Key_Q) {
    onReadStateRequested(m_list->selectedMailIds(), true);
    return;
  }
  if (ctrl && key == Qt::Key_U) {
    onReadStateRequested(m_list->selectedMailIds(), false);
    return;
  }
  QMainWindow::keyPressEvent(e);
}

// Delete → 지운편지함으로 이동 (로컬 DB only). In 지운편지함, Delete asks
// before permanently removing the row.
void MainWindow::onDeleteRequested(const QVector<qint64>& ids,
                                   bool permanent) {
  if (ids.isEmpty()) {
    return;
  }
  if (permanent) {
    deleteMailPermanently(ids);
    return;
  }
  QVector<qint64> moveIds;
  QVector<qint64> trashIds;
  for (qint64 id : ids) {
    const MailRow r = m_db.getMail(id).row;
    if (r.id <= 0) {
      continue;
    }
    if (isDeletedFolder(r.folder)) {
      trashIds.append(id);
      continue;
    }
    moveIds.append(id);
  }
  if (!moveIds.isEmpty()) {
    moveToDeleted(moveIds);
  }
  if (!trashIds.isEmpty()) {
    deleteMailPermanently(trashIds);
  }
}

void MainWindow::moveToDeleted(const QVector<qint64>& ids) {
  if (ids.isEmpty()) {
    return;
  }
  const int n = m_db.moveToFolder(ids, kDeleted);
  refreshSidebar();
  reloadList();
  setStatus(QStringLiteral("%1통을 지운편지함으로 이동 (로컬 DB 기준 · "
                           "Outlook 원본은 그대로)").arg(n));
}

bool MainWindow::confirmAction(const QString& title, const QString& text) {
  if (m_confirm) {
    return m_confirm(title, text);
  }
  return QMessageBox::question(this, title, text,
                               QMessageBox::Yes | QMessageBox::No,
                               QMessageBox::No) == QMessageBox::Yes;
}

void MainWindow::deleteMailPermanently(const QVector<qint64>& ids) {
  const QString text =
      QStringLiteral("선택한 %1통을 Sol Mail 로컬 DB에서 영구 삭제할까요?\n"
                     "· 로컬 DB 기준으로만 삭제되며 Classic Outlook 원본 "
                     "서버 메일은 그대로 남습니다.\n"
                     "· 첨부 파일은 정리 후보에서 나중에 정리됩니다.")
          .arg(ids.size());
  if (!confirmAction(QStringLiteral("영구 삭제 확인"), text)) {
    return;
  }
  QString walWarning;
  const int n = m_db.deleteMails(ids, &walWarning);
  refreshSidebar();
  reloadList();
  QString msg = QStringLiteral("%1통을 로컬 DB에서 영구 삭제 "
                               "(Outlook 원본은 그대로)").arg(n);
  if (!walWarning.isEmpty()) {
    msg += QStringLiteral(" · WAL 정리 경고: ") + walWarning;
  }
  setStatus(msg);
}
