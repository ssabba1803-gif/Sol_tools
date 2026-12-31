#include "ui/FolderSidebar.h"

#include <QHeaderView>
#include <QTreeWidget>
#include <QVBoxLayout>

FolderSidebar::FolderSidebar(QWidget* parent) : QWidget(parent) {
  setObjectName(QStringLiteral("sidebarPane"));
  setMinimumWidth(150);
  auto* outer = new QVBoxLayout(this);
  outer->setContentsMargins(8, 10, 4, 8);
  outer->setSpacing(0);
  m_tree = new QTreeWidget(this);
  m_tree->setObjectName(QStringLiteral("folderTree"));
  m_tree->setColumnCount(2);
  m_tree->setHeaderHidden(true);
  m_tree->setRootIsDecorated(true);
  m_tree->setIndentation(14);
  m_tree->setUniformRowHeights(false);
  m_tree->setSelectionMode(QAbstractItemView::SingleSelection);
  m_tree->setFocusPolicy(Qt::NoFocus);
  m_tree->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  m_tree->setAnimated(false);
  m_tree->header()->setStretchLastSection(false);
  m_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
  m_tree->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
  outer->addWidget(m_tree);
  connect(m_tree, &QTreeWidget::itemClicked, this,
          &FolderSidebar::onItemClicked);
  connect(m_tree, &QTreeWidget::itemCollapsed, this,
          [this](QTreeWidgetItem* it) {
            m_collapsed.insert(it->data(0, Qt::UserRole).toString());
          });
  connect(m_tree, &QTreeWidget::itemExpanded, this,
          [this](QTreeWidgetItem* it) {
            m_collapsed.remove(it->data(0, Qt::UserRole).toString());
          });
}

QTreeWidgetItem* FolderSidebar::addLeaf(QTreeWidgetItem* parent,
                                        const QString& text, const QString& key,
                                        int count) {
  const QStringList cols{text, QString::number(count)};
  auto* it = new QTreeWidgetItem(parent, cols);
  it->setData(0, Qt::UserRole, key);
  it->setTextAlignment(1, Qt::AlignRight | Qt::AlignVCenter);
  it->setForeground(1, QColor(QStringLiteral("#7C7C90")));
  it->setForeground(0, QColor(QStringLiteral("#C9C9D8")));
  it->setSizeHint(0, QSize(0, 28));
  m_items.insert(key, it);
  return it;
}

QTreeWidgetItem* FolderSidebar::itemFor(const QString& key) const {
  return m_items.value(key, nullptr);
}

void FolderSidebar::applyExpansion() {
  const bool srv = !m_collapsed.contains(QStringLiteral("server"));
  const bool ai = !m_collapsed.contains(QStringLiteral("ai"));
  const bool pst = !m_collapsed.contains(QStringLiteral("pst"));
  m_serverRoot->setExpanded(srv);
  m_aiRoot->setExpanded(ai);
  m_pstRoot->setExpanded(pst);
  for (auto it = m_items.constBegin(); it != m_items.constEnd(); ++it) {
    if (!m_collapsed.contains(it.key())) {
      it.value()->setExpanded(true);
    }
  }
}

void FolderSidebar::selectKey(const QString& key) {
  if (m_currentKey == key || !m_items.contains(key)) {
    return;
  }
  m_currentKey = key;
  QTreeWidgetItem* it = m_items.value(key, nullptr);
  if (it) {
    m_tree->setCurrentItem(it);
  }
}

void FolderSidebar::onItemClicked(QTreeWidgetItem* item, int col) {
  Q_UNUSED(col);
  if (!item) {
    return;
  }
  const QString key = item->data(0, Qt::UserRole).toString();
  if (key == QStringLiteral("server") || key == QStringLiteral("ai") ||
      key == QStringLiteral("pst")) {
    item->setExpanded(!item->isExpanded());
    return;
  }
  if (key.isEmpty() || key == m_currentKey) {
    return;
  }
  m_currentKey = key;
  emit keyActivated(key);
}
