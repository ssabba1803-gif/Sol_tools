#include "ui/MailListView.h"

#include <QKeyEvent>

namespace {

bool isNavKey(int key) {
  return key == Qt::Key_Up || key == Qt::Key_Down || key == Qt::Key_Home ||
         key == Qt::Key_End || key == Qt::Key_PageUp ||
         key == Qt::Key_PageDown;
}

}  // namespace





void MailListView::setCurrentOnly(int row) {
  QListWidgetItem* it = item(row);
  if (isHeader(it)) {
    return;
  }
  clearSelection();
  it->setSelected(true);
  selectionModel()->setCurrentIndex(model()->index(row, 0),
                                    QItemSelectionModel::NoUpdate);
  scrollToItem(it);
}

void MailListView::selectRangeTo(int row) {
  if (isHeader(item(row))) {
    return;
  }
  const int cur = currentRow();
  if (m_anchorRow < 0 || isHeader(item(m_anchorRow))) {
    m_anchorRow = (cur >= 0 && !isHeader(item(cur))) ? cur : row;
  }
  const int lo = qMin(m_anchorRow, row);
  const int hi = qMax(m_anchorRow, row);
  clearSelection();
  for (int r = lo; r <= hi; ++r) {
    if (!isHeader(item(r))) {
      item(r)->setSelected(true);
    }
  }
  selectionModel()->setCurrentIndex(model()->index(row, 0),
                                    QItemSelectionModel::NoUpdate);
  scrollToItem(item(row));
}

void MailListView::selectAllMails() {
  const QVector<int> rows = selectableRows();
  if (rows.isEmpty()) {
    return;
  }
  clearSelection();
  for (int r : rows) {
    item(r)->setSelected(true);
  }
  const int cur = currentRow();
  const int anchor = (cur >= 0 && !isHeader(item(cur))) ? cur : rows.first();
  m_anchorRow = anchor;
  if (isHeader(currentItem())) {
    selectionModel()->setCurrentIndex(model()->index(anchor, 0),
                                      QItemSelectionModel::NoUpdate);
  }
}

void MailListView::navigateTo(Qt::Key key, bool extend) {
  const QVector<int> rows = selectableRows();
  if (rows.isEmpty()) {
    return;
  }
  const int pos = rows.indexOf(currentRow());
  int target = pos < 0 ? 0 : pos;
  const bool toEnd = key == Qt::Key_Up || key == Qt::Key_End ||
                     key == Qt::Key_PageUp;
  if (pos < 0 && toEnd) {
    target = int(rows.size()) - 1;
  }
  const int page = qMax(1, viewport()->height() / 68);
  if (key == Qt::Key_Up) target -= 1;
  if (key == Qt::Key_Down) target += 1;
  if (key == Qt::Key_Home) target = 0;
  if (key == Qt::Key_End) target = int(rows.size()) - 1;
  if (key == Qt::Key_PageUp) target -= page;
  if (key == Qt::Key_PageDown) target += page;
  const int last = int(rows.size()) - 1;
  const int row = rows.at(qBound(0, target, last));
  if (extend) {
    selectRangeTo(row);
    return;
  }
  m_anchorRow = row;
  setCurrentOnly(row);
}

void MailListView::onEnterPressed() {
  const qint64 id = currentMailId();
  if (id > 0) {
    emit mailActivated(id);
  }
}

void MailListView::onDeletePressed(bool permanent) {
  const QVector<qint64> ids = selectedMailIds();
  if (ids.isEmpty()) {
    return;
  }
  emit deleteRequested(ids, permanent);
}

void MailListView::keyPressEvent(QKeyEvent* e) {
  const int key = e->key();
  const Qt::KeyboardModifiers mods = e->modifiers();
  const bool enter = key == Qt::Key_Return || key == Qt::Key_Enter;
  if (enter) {
    onEnterPressed();
    return;
  }
  if (key == Qt::Key_Delete) {
    onDeletePressed((mods & Qt::ShiftModifier) != 0);
    return;
  }
  if (key == Qt::Key_A && (mods & Qt::ControlModifier) != 0) {
    selectAllMails();
    return;
  }
  if (isNavKey(key)) {
    navigateTo(static_cast<Qt::Key>(key),
               (mods & Qt::ShiftModifier) != 0);
    return;
  }
  QListWidget::keyPressEvent(e);
}
