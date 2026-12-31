#include <QHeaderView>
#include <QTreeWidget>

#include "ui/FolderSidebar.h"

namespace {
const QString kPstPrefix = QStringLiteral("PST/");
}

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

// "PST/Archive2019/받은편지함/2024" -> PST 편지함 > Archive2019 > 받은편지함 >
// 2024, each node keeping the full folder path as its filter key.
QTreeWidgetItem* FolderSidebar::ensurePstFolder(QTreeWidgetItem* root,
                                                const QString& folderPath) {
  const QString full = QStringLiteral("folder:") + folderPath;
  if (m_items.contains(full)) {
    return m_items.value(full);
  }
  const QString rel = folderPath.mid(int(kPstPrefix.size()));
  QStringList parts = rel.split(QLatin1Char('/'), Qt::SkipEmptyParts);
  if (parts.isEmpty()) {
    parts.append(QStringLiteral("PST"));
  }
  QTreeWidgetItem* parent = root;
  QString acc = kPstPrefix;
  for (int i = 0; i < parts.size(); ++i) {
    acc = i == 0 ? kPstPrefix + parts.at(0)
                 : acc + QLatin1Char('/') + parts.at(i);
    const QString key = QStringLiteral("folder:") + acc;
    QTreeWidgetItem* node = m_items.value(key, nullptr);
    if (!node) {
      node = addLeaf(parent, parts.at(i), key, 0);
    }
    parent = node;
  }
  return m_items.value(full, nullptr);
}

QTreeWidgetItem* FolderSidebar::addRoot(const QString& text,
                                        const QString& tag) {
  QFont rootFont = font();
  rootFont.setBold(true);
  const QStringList cols{text, QString()};
  auto* root = new QTreeWidgetItem(m_tree, cols);
  root->setData(0, Qt::UserRole, tag);
  root->setFont(0, rootFont);
  root->setForeground(0, QColor(QStringLiteral("#8E8EA3")));
  root->setSizeHint(0, QSize(0, 30));
  return root;
}

int FolderSidebar::sumFolder(const SidebarCounts& c,
                             const QString& path) const {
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
  return sum;
}

void FolderSidebar::fillAi(const SidebarCounts& c) {
  addLeaf(m_aiRoot, QStringLiteral("🔴 지금 볼 것"), QStringLiteral("prio:0"),
          c.now);
  addLeaf(m_aiRoot, QStringLiteral("🟡 대기 중"), QStringLiteral("prio:1"),
          c.waiting);
  addLeaf(m_aiRoot, QStringLiteral("⚪ 참고 · 공지"), QStringLiteral("prio:2"),
          c.info);
  addLeaf(m_aiRoot, QStringLiteral("전체 백업"), QStringLiteral("all"),
          c.total);
  addLeaf(m_aiRoot, QStringLiteral("월요 정리 후보"),
          QStringLiteral("cleanup"), c.cleanup);
}

void FolderSidebar::fillPst(const SidebarCounts& c) {
  QStringList pstFolders;
  for (auto it = c.folders.constBegin(); it != c.folders.constEnd(); ++it) {
    if (it.key().startsWith(kPstPrefix, Qt::CaseInsensitive)) {
      pstFolders.append(it.key());
    }
  }
  pstFolders.sort(Qt::CaseInsensitive);
  for (const QString& path : pstFolders) {
    ensurePstFolder(m_pstRoot, path);
  }
  for (auto it = m_items.constBegin(); it != m_items.constEnd(); ++it) {
    const QString path = it.key().mid(7);
    const bool pst = path.startsWith(kPstPrefix, Qt::CaseInsensitive) &&
                     it.key().startsWith(QStringLiteral("folder:"));
    if (pst) {
      it.value()->setText(1, QString::number(sumFolder(c, path)));
    }
  }
  if (pstFolders.isEmpty()) {
    addLeaf(m_pstRoot, QStringLiteral("(불러온 PST 없음)"), QString(), 0);
  }
}

void FolderSidebar::setCounts(const SidebarCounts& c,
                              const QStringList& extraFolders) {
  m_syncing = true;
  m_tree->clear();
  m_items.clear();
  m_serverRoot = addRoot(QStringLiteral("서버 메일함"),
                         QStringLiteral("server"));
  m_aiRoot = addRoot(QStringLiteral("AI 분류"), QStringLiteral("ai"));
  m_pstRoot = addRoot(QStringLiteral("PST 편지함"), QStringLiteral("pst"));
  fillServer(c, extraFolders);
  fillAi(c);
  fillPst(c);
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
