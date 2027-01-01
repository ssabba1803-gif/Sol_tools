#pragma once

#include <QListWidget>
#include <QPushButton>
#include <QToolButton>

#include "ui/MailListView.h"
#include "ui/MainWindow.h"

namespace aichatui {

inline QPushButton* chipByText(MainWindow& w, const QString& text) {
  for (QPushButton* b :
       w.findChildren<QPushButton*>(QStringLiteral("chipBtn"))) {
    if (b->text() == text) {
      return b;
    }
  }
  return nullptr;
}

inline QToolButton* aiButton(MainWindow& w) {
  for (QToolButton* b :
       w.findChildren<QToolButton*>(QStringLiteral("barBtn"))) {
    if (b->text() == QStringLiteral("AI")) {
      return b;
    }
  }
  return nullptr;
}

inline bool flagRole(MailListView* lv, qint64 id) {
  for (int i = 0; i < lv->count(); ++i) {
    QListWidgetItem* it = lv->item(i);
    if (it->data(listroles::HeaderRole).toBool()) {
      continue;
    }
    if (it->data(listroles::IdRole).toLongLong() == id) {
      return it->data(listroles::FlagRole).toBool();
    }
  }
  return false;
}

inline int rowFor(MailListView* lv, qint64 id) {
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

}  // namespace aichatui
