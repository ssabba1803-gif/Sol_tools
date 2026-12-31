#include "ui/MailListView.h"

#include <algorithm>

bool MailListView::isHeader(QListWidgetItem* it) const {
  return !it || it->data(listroles::HeaderRole).toBool();
}

QVector<int> MailListView::selectableRows() const {
  QVector<int> rows;
  for (int i = 0; i < count(); ++i) {
    if (!isHeader(item(i))) {
      rows.append(i);
    }
  }
  return rows;
}

int MailListView::selectedCount() const {
  int n = 0;
  for (QListWidgetItem* it : selectedItems()) {
    if (!isHeader(it)) {
      ++n;
    }
  }
  return n;
}

QVector<qint64> MailListView::selectedMailIds() const {
  QVector<QPair<int, qint64>> hits;
  for (QListWidgetItem* it : selectedItems()) {
    if (isHeader(it)) {
      continue;
    }
    hits.append({row(it), it->data(listroles::IdRole).toLongLong()});
  }
  std::sort(hits.begin(), hits.end(),
            [](const QPair<int, qint64>& a, const QPair<int, qint64>& b) {
              return a.first < b.first;
            });
  QVector<qint64> ids;
  for (const auto& h : hits) {
    ids.append(h.second);
  }
  return ids;
}

void MailListView::setReadState(qint64 id, bool read) {
  for (int i = 0; i < count(); ++i) {
    QListWidgetItem* it = item(i);
    if (isHeader(it)) {
      continue;
    }
    if (it->data(listroles::IdRole).toLongLong() != id) {
      continue;
    }
    it->setData(listroles::ReadRole, read);
    viewport()->update();
    return;
  }
}

qint64 MailListView::currentMailId() const {
  QListWidgetItem* it = currentItem();
  if (isHeader(it)) {
    return 0;
  }
  return it->data(listroles::IdRole).toLongLong();
}

int MailListView::selectableCount() const {
  int n = 0;
  for (int i = 0; i < count(); ++i) {
    if (!isHeader(item(i))) {
      ++n;
    }
  }
  return n;
}

QStringList MailListView::sectionTitles() const {
  QStringList out;
  for (int i = 0; i < count(); ++i) {
    QListWidgetItem* it = item(i);
    if (isHeader(it)) {
      out.append(it->data(listroles::TitleRole).toString());
    }
  }
  return out;
}

void MailListView::onCurrentChanged(QListWidgetItem* cur,
                                    QListWidgetItem* prev) {
  Q_UNUSED(prev);
  if (m_syncing || isHeader(cur)) return;
  emit mailSelected(cur->data(listroles::IdRole).toLongLong());
}

void MailListView::onItemDoubleClicked(QListWidgetItem* item) {
  if (isHeader(item)) {
    return;
  }
  const qint64 id = item->data(listroles::IdRole).toLongLong();
  if (id > 0) {
    emit mailActivated(id);
  }
}
