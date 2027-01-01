#include <QDateTime>
#include <QDir>
#include <QGuiApplication>
#include <QImage>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrl>

#include <memory>

#include "core/AppPaths.h"
#include "core/AttachmentStore.h"
#include "ui/MailListView.h"
#include "ui/MailPopupWindow.h"
#include "ui/MailPreview.h"
#include "ui/MainWindow.h"

void MainWindow::markMailRead(qint64 id) {
  if (m_badgeIds.remove(id) > 0 && m_badgeIds.isEmpty()) {
    clearBadge();
  }
  if (id <= 0) {
    return;
  }
  // Reading a mail dims its row (읽은 메일 어둡게) in the inbox list.
  if (m_db.markRead(id, QDateTime::currentMSecsSinceEpoch())) {
    m_list->setReadState(id, true);
    updateAiChatContext();
  }
}

void MainWindow::onMailSelected(qint64 id) {
  m_currentMailId = id;
  updateAiChatContext();
  if (id <= 0) {
    m_preview->clearMail();
    return;
  }
  markMailRead(id);
  const MailDetail d = m_db.getMail(id);
  if (d.row.id <= 0) {
    m_preview->clearMail();
    return;
  }
  const QString root = apppaths::attachmentsDir();
  QHash<QString, QString> cidFiles;
  for (const AttachmentRow& a : d.attachments) {
    if (a.contentId.isEmpty() || a.relPath.isEmpty()) {
      continue;
    }
    cidFiles.insert(a.contentId, QDir(root).filePath(a.relPath));
  }
  m_preview->setMail(d, cidFiles, root);
}

// Double-click: open the mail in its own window, like Outlook.
void MainWindow::onMailActivated(qint64 id) {
  if (id <= 0) {
    return;
  }
  openMailPopup(id);
}

void MainWindow::openMailPopup(qint64 id) {
  const MailDetail d = m_db.getMail(id);
  if (d.row.id <= 0) {
    return;
  }
  markMailRead(id);
  if (!m_popup) {
    m_popup = new MailPopupWindow(this);
    connect(m_popup, &MailPopupWindow::showImagesRequested, this,
            &MainWindow::onShowImages);
    connect(m_popup->preview(), &MailPreview::attachmentsSaved, this,
            [this](int n, const QString& dir) {
              setStatus(QStringLiteral("첨부 %1개 저장 → %2").arg(n).arg(dir));
            });
  }
  const QString root = apppaths::attachmentsDir();
  QHash<QString, QString> cidFiles;
  for (const AttachmentRow& a : d.attachments) {
    if (a.contentId.isEmpty() || a.relPath.isEmpty()) {
      continue;
    }
    cidFiles.insert(a.contentId, QDir(root).filePath(a.relPath));
  }
  m_popup->setMail(d, cidFiles, root);
  m_popup->show();
  // Offscreen (tests/CI) platforms have no window to raise.
  if (!QGuiApplication::platformName().contains(QStringLiteral("offscreen"))) {
    m_popup->raise();
    m_popup->activateWindow();
  }
}
