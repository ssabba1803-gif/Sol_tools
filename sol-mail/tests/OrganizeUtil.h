#pragma once

#include <QAction>
#include <QCoreApplication>
#include <QHash>
#include <QListWidget>
#include <QMenu>
#include <QTest>

#include "core/MailDatabase.h"
#include "ui/MailListView.h"
#include "ui/MainWindow.h"

namespace orgutil {

inline QHash<QString, qint64> idsByKey(MainWindow* w) {
  QHash<QString, qint64> out;
  MailQuery q;
  q.limit = 100;
  for (const MailRow& r : w->db()->listMails(q)) {
    out.insert(r.sourceKey, r.id);
  }
  return out;
}

inline int rowForId(MailListView* lv, qint64 id) {
  for (int i = 0; i < lv->count(); ++i) {
    QListWidgetItem* it = lv->item(i);
    if (it->data(listroles::HeaderRole).toBool()) {
      continue;
    }
    if (it->data(listroles::IdRole).toLongLong() == id) {
      return i;
    }
  }
  return -1;
}

// Selectable mails in display order (section headers skipped).
inline QVector<qint64> orderedIds(MailListView* lv) {
  QVector<qint64> ids;
  for (int i = 0; i < lv->count(); ++i) {
    QListWidgetItem* it = lv->item(i);
    if (it->data(listroles::HeaderRole).toBool()) {
      continue;
    }
    ids.append(it->data(listroles::IdRole).toLongLong());
  }
  return ids;
}

inline QPoint rowCenter(MailListView* lv, int row) {
  return lv->visualItemRect(lv->item(row)).center();
}

inline void clickRow(MailListView* lv, int row, Qt::KeyboardModifiers mods) {
  QTest::mouseClick(lv->viewport(), Qt::LeftButton, mods,
                    rowCenter(lv, row));
  QTest::qWait(20);
}

inline bool readRole(MailListView* lv, int row) {
  return lv->item(row)->data(listroles::ReadRole).toBool();
}

inline void invokeMenu(MainWindow* w, MailListView* lv, int row) {
  QMetaObject::invokeMethod(w, "onListContextMenu", Qt::DirectConnection,
                            Q_ARG(QPoint, rowCenter(lv, row)));
  QTest::qWait(40);
}

inline QAction* actionNamed(QMenu* menu, const QString& text) {
  const QList<QAction*> acts = menu->actions();
  for (QAction* a : acts) {
    const bool hit = !a->isSeparator() && a->text() == text;
    if (hit) {
      return a;
    }
  }
  return nullptr;
}

inline QStringList actionTexts(QMenu* menu) {
  QStringList out;
  for (QAction* a : menu->actions()) {
    const bool sep = a->isSeparator();
    out.append(sep ? QString() : a->text());
  }
  out.removeAll(QString());
  return out;
}

inline void triggerAndClose(MainWindow* w, const QString& text) {
  QMenu* menu = w->listMenu();
  QAction* act = menu ? actionNamed(menu, text) : nullptr;
  if (act != nullptr) {
    act->trigger();
  }
  if (menu != nullptr) {
    menu->close();
  }
  QTest::qWait(40);
}

}  // namespace orgutil
