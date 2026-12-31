#include <QTreeWidget>

#include "ui/FolderSidebar.h"

namespace {
const QString kPstPrefix = QStringLiteral("PST/");
}

void FolderSidebar::fillServer(const SidebarCounts& c,
                               const QStringList& extraFolders) {
  addLeaf(m_serverRoot, QStringLiteral("받은편지함"),
          QStringLiteral("folder:INBOX"), c.inbox);
  addLeaf(m_serverRoot, QStringLiteral("보낸편지함"),
          QStringLiteral("folder:Sent"), c.sent);
  addLeaf(m_serverRoot, QStringLiteral("지운편지함"),
          QStringLiteral("folder:Deleted"), c.deleted);
  QStringList paths;
  for (auto it = c.folders.constBegin(); it != c.folders.constEnd(); ++it) {
    const QString f = it.key();
    const bool special = f == QStringLiteral("INBOX") ||
                         f == QStringLiteral("Sent") ||
                         f == QStringLiteral("Deleted") ||
                         f.startsWith(kPstPrefix, Qt::CaseInsensitive);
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
    const QString path = key.mid(7);
    const bool fixed = path == QStringLiteral("INBOX") ||
                       path == QStringLiteral("Sent") ||
                       path == QStringLiteral("Deleted") ||
                       !key.startsWith(QStringLiteral("folder:"));
    if (fixed) {
      continue;
    }
    it.value()->setText(1, QString::number(sumFolder(c, path)));
  }
}

