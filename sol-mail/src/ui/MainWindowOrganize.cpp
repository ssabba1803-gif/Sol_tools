#include <QClipboard>
#include <QDateTime>
#include <QGuiApplication>
#include <QListWidget>
#include <QMenu>

#include "ui/MailListView.h"
#include "ui/MainWindow.h"

// v1.4 right-click menu on the mail list. When several mails are selected
// (Ctrl/Shift click) every action applies to the whole selection, like
// Outlook; right-clicking an unselected row selects just that row first.
void MainWindow::onListContextMenu(const QPoint& pos) {
  if (m_listMenu) {
    QMenu* old = m_listMenu;
    m_listMenu = nullptr;
    old->hide();
    old->deleteLater();
  }
  QListWidgetItem* it = m_list->itemAt(pos);
  if (!it || it->data(listroles::HeaderRole).toBool()) {
    return;
  }
  if (!it->isSelected()) {
    m_list->selectRow(m_list->row(it));
  }
  const QVector<qint64> ids = m_list->selectedMailIds();
  if (ids.isEmpty()) {
    return;
  }
  const qint64 clicked = it->data(listroles::IdRole).toLongLong();
  auto* menu = new QMenu(this);
  menu->setObjectName(QStringLiteral("mailContextMenu"));
  m_listMenu = menu;
  menu->addAction(QStringLiteral("열기(별도 창)"), this,
                  [this, clicked]() { openMailPopup(clicked); });
  menu->addSeparator();
  menu->addAction(QStringLiteral("읽음으로 표시"), this,
                  [this, ids]() { onReadStateRequested(ids, true); });
  menu->addAction(QStringLiteral("안 읽음으로 표시"), this,
                  [this, ids]() { onReadStateRequested(ids, false); });
  const bool flagged = m_db.getMail(clicked).row.flagged;
  menu->addAction(flagged ? QStringLiteral("고정 해제")
                          : QStringLiteral("고정"),
                  this, [this, ids, flagged]() {
                    toggleFlags(ids, !flagged);
                  });
  menu->addSeparator();
  menu->addAction(QStringLiteral("지운편지함으로 이동"), this,
                  [this, ids]() { moveToDeleted(ids); });
  menu->addAction(QStringLiteral("영구 삭제"), this,
                  [this, ids]() { onDeleteRequested(ids, true); });
  menu->addSeparator();
  menu->addAction(QStringLiteral("제목 복사"), this,
                  [this, ids]() { copySelectionField(ids, true); });
  menu->addAction(QStringLiteral("보낸사람 주소 복사"), this,
                  [this, ids]() { copySelectionField(ids, false); });
  connect(menu, &QMenu::aboutToHide, this, [this, menu]() {
    if (m_listMenu == menu) {
      m_listMenu = nullptr;
    }
    menu->deleteLater();
  });
  // Offscreen (tests/CI) platforms cannot pop up a real menu window.
  if (QGuiApplication::platformName().contains(QStringLiteral("offscreen"))) {
    return;
  }
  menu->popup(m_list->viewport()->mapToGlobal(pos));
}

// Ctrl+Q (읽음) / Ctrl+U (안 읽음) and menu 읽음/안 읽음 — bulk on selection.
void MainWindow::onReadStateRequested(const QVector<qint64>& ids, bool read) {
  if (ids.isEmpty()) {
    return;
  }
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  m_db.setReadState(ids, read, now);
  for (qint64 id : ids) {
    m_list->setReadState(id, read);
    if (read) {
      m_badgeIds.remove(id);
    }
  }
  if (read && m_badgeIds.isEmpty()) {
    clearBadge();
  }
  const QString verb = read ? QStringLiteral("읽음으로 표시")
                            : QStringLiteral("안 읽음으로 표시");
  setStatus(QStringLiteral("%1통을 %2").arg(ids.size()).arg(verb));
  updateAiChatContext();
}

void MainWindow::copySelectionField(const QVector<qint64>& ids, bool subject) {
  QStringList parts;
  for (qint64 id : ids) {
    const MailDetail d = m_db.getMail(id);
    if (d.row.id <= 0) {
      continue;
    }
    parts.append(subject ? d.row.subject : d.row.fromAddr);
  }
  if (parts.isEmpty()) {
    return;
  }
  QGuiApplication::clipboard()->setText(parts.join(QStringLiteral("\n")));
  const QString what =
      subject ? QStringLiteral("제목") : QStringLiteral("보낸사람 주소");
  setStatus(QStringLiteral("%1 %2건 복사").arg(what).arg(parts.size()));
}
