#pragma once

#include <QHash>
#include <QSet>
#include <QStringList>
#include <QWidget>

class QTreeWidget;
class QTreeWidgetItem;

struct SidebarCounts {
  int inbox = 0;
  int sent = 0;
  QHash<QString, int> folders;
  int now = 0;
  int waiting = 0;
  int info = 0;
  int total = 0;
  int cleanup = 0;
};

// Collapsible two-section folder tree:
//  서버 메일함 (받은편지함 / 보낸편지함 / 기타 동기화 폴더, nested paths)
//  백업 · AI 분류 (🔴 지금 볼 것 / 🟡 대기 중 / ⚪ 참고 · 공지 / 전체 백업 /
//                   월요 정리 후보)
class FolderSidebar : public QWidget {
  Q_OBJECT
 public:
  explicit FolderSidebar(QWidget* parent = nullptr);
  void setCounts(const SidebarCounts& counts,
                 const QStringList& extraFolders);
  void selectKey(const QString& key);
  QString currentKey() const { return m_currentKey; }
  QTreeWidget* tree() const { return m_tree; }
  QTreeWidgetItem* serverRoot() const { return m_serverRoot; }
  QTreeWidgetItem* backupRoot() const { return m_backupRoot; }
  QTreeWidgetItem* itemFor(const QString& key) const;

 signals:
  void keyActivated(const QString& key);

 private slots:
  void onItemClicked(QTreeWidgetItem* item, int col);

 private:
  QTreeWidgetItem* ensureFolder(QTreeWidgetItem* root, const QString& path);
  QTreeWidgetItem* addLeaf(QTreeWidgetItem* parent, const QString& text,
                           const QString& key, int count);
  void applyExpansion();
  QTreeWidget* m_tree = nullptr;
  QTreeWidgetItem* m_serverRoot = nullptr;
  QTreeWidgetItem* m_backupRoot = nullptr;
  QHash<QString, QTreeWidgetItem*> m_items;
  QSet<QString> m_collapsed;
  QString m_currentKey;
  bool m_syncing = false;
};
