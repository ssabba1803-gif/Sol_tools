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
  int deleted = 0;
  QHash<QString, int> folders;
  int now = 0;
  int waiting = 0;
  int info = 0;
  int total = 0;
  int cleanup = 0;
};

// Collapsible three-section folder tree (v1.3):
//  서버 메일함 (받은편지함 / 보낸편지함 / 지운편지함 / 기타 동기화 폴더)
//  AI 분류     (🔴 지금 볼 것 / 🟡 대기 중 / ⚪ 참고 · 공지 / 전체 백업 /
//                월요 정리 후보)
//  PST 편지함  (PST 불러오기로 가져온 .pst 파일별 폴더)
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
  QTreeWidgetItem* backupRoot() const { return m_aiRoot; }
  QTreeWidgetItem* aiRoot() const { return m_aiRoot; }
  QTreeWidgetItem* pstRoot() const { return m_pstRoot; }
  QTreeWidgetItem* itemFor(const QString& key) const;

 signals:
  void keyActivated(const QString& key);

 private slots:
  void onItemClicked(QTreeWidgetItem* item, int col);

 private:
  QTreeWidgetItem* ensureFolder(QTreeWidgetItem* root, const QString& path);
  QTreeWidgetItem* ensurePstFolder(QTreeWidgetItem* root,
                                   const QString& folderPath);
  QTreeWidgetItem* addLeaf(QTreeWidgetItem* parent, const QString& text,
                           const QString& key, int count);
  QTreeWidgetItem* addRoot(const QString& text, const QString& tag);
  void applyExpansion();
  void fillServer(const SidebarCounts& c, const QStringList& extraFolders);
  void fillAi(const SidebarCounts& c);
  void fillPst(const SidebarCounts& c);
  int sumFolder(const SidebarCounts& c, const QString& path) const;
  QTreeWidget* m_tree = nullptr;
  QTreeWidgetItem* m_serverRoot = nullptr;
  QTreeWidgetItem* m_aiRoot = nullptr;
  QTreeWidgetItem* m_pstRoot = nullptr;
  QHash<QString, QTreeWidgetItem*> m_items;
  QSet<QString> m_collapsed;
  QString m_currentKey;
  bool m_syncing = false;
};
