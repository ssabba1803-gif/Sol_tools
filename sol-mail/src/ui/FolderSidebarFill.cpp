#include <QHeaderView>
#include <QTreeWidget>

#include "ui/FolderSidebar.h"

QTreeWidgetItem* FolderSidebar::ensureFolder(QTreeWidgetItem* root,
                                             const QString& path) {
  const QString key = QStringLiteral("folder:") + path;
  if (m_items.contains(key)) {
    return m_items.value(key);
  }
  const int slash = int(path.lastIndexOf(QLatin1Char('/')));
  QTreeWidgetItem* parent = root;
  if (slash > 0) {
    parent = ensureFolder(root, path.left(slash));
  }
  const QString leaf =
      slash > 0 ? path.mid(slash + 1) : path;
  return addLeaf(parent, leaf, key, 0);
}

void FolderSidebar::setCounts(const SidebarCounts& c,
                              const QStringList& extraFolders) {
  m_syncing = true;
  m_tree->clear();
  m_items.clear();
  QFont rootFont = font();
  rootFont.setBold(true);
  const QStringList srv{QStringLiteral("서버 메일함"), QString()};
  m_serverRoot = new QTreeWidgetItem(m_tree, srv);
  m_serverRoot->setData(0, Qt::UserRole, QStringLiteral("server"));
  m_serverRoot->setFont(0, rootFont);
  m_serverRoot->setForeground(0, QColor(QStringLiteral("#8E8EA3")));
  m_serverRoot->setSizeHint(0, QSize(0, 30));
  const QStringList bkp{QStringLiteral("백업 · AI 분류"), QString()};
  m_backupRoot = new QTreeWidgetItem(m_tree, bkp);
  m_backupRoot->setData(0, Qt::UserRole, QStringLiteral("backup"));
  m_backupRoot->setFont(0, rootFont);
  m_backupRoot->setForeground(0, QColor(QStringLiteral("#8E8EA3")));
  m_backupRoot->setSizeHint(0, QSize(0, 30));
  addLeaf(m_serverRoot, QStringLiteral("받은편지함"),
          QStringLiteral("folder:INBOX"), c.inbox);
  addLeaf(m_serverRoot, QStringLiteral("보낸편지함"),
          QStringLiteral("folder:Sent"), c.sent);
  QStringList paths;
  for (auto it = c.folders.constBegin(); it != c.folders.constEnd(); ++it) {
    const QString f = it.key();
    const bool special = f == QStringLiteral("INBOX") ||
                         f == QStringLiteral("Sent");
    if (!special && !f.isEmpty()) {
      paths.append(f);
    }
  }
  for (const QString& f : extraFolders) {
    if (!paths.contains(f, Qt::CaseInsensitive)) {
      paths.append(f);
    }
  }
  paths.sort(Qt::CaseInsensitive);
  for (const QString& p : paths) {
    ensureFolder(m_serverRoot, p);
  }
  for (auto it = m_items.constBegin(); it != m_items.constEnd(); ++it) {
    const QString key = it.key();
    if (!key.startsWith(QStringLiteral("folder:"))) {
      continue;
    }
    const QString path = key.mid(7);
    if (path == QStringLiteral("INBOX") || path == QStringLiteral("Sent")) {
      continue;
    }
    int sum = 0;
    for (auto f = c.folders.constBegin(); f != c.folders.constEnd(); ++f) {
      const QString fk = f.key();
      const bool match = fk.compare(path, Qt::CaseInsensitive) == 0 ||
                         fk.startsWith(path + QLatin1Char('/'),
                                       Qt::CaseInsensitive);
      if (match) {
        sum += f.value();
      }
    }
    it.value()->setText(1, QString::number(sum));
  }
  addLeaf(m_backupRoot, QStringLiteral("🔴 지금 볼 것"), QStringLiteral("prio:0"),
          c.now);
  addLeaf(m_backupRoot, QStringLiteral("🟡 대기 중"), QStringLiteral("prio:1"),
          c.waiting);
  addLeaf(m_backupRoot, QStringLiteral("⚪ 참고 · 공지"), QStringLiteral("prio:2"),
          c.info);
  addLeaf(m_backupRoot, QStringLiteral("전체 백업"), QStringLiteral("all"),
          c.total);
  addLeaf(m_backupRoot, QStringLiteral("월요 정리 후보"),
          QStringLiteral("cleanup"), c.cleanup);
  if (!m_items.contains(m_currentKey)) {
    m_currentKey = QStringLiteral("all");
  }
  applyExpansion();
  QTreeWidgetItem* sel = m_items.value(m_currentKey, nullptr);
  if (sel) {
    m_tree->setCurrentItem(sel);
  }
  m_syncing = false;
}

