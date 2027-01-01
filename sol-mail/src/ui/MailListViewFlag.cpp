#include "ui/MailListView.h"

#include "ui/MailListFlag.h"

// v1.5: clicking the star at the right of a row toggles its 고정 flag without
// changing the multi-selection; the list header and preview mirror the state.
bool MailListView::handleFlagClick(const QPoint& pos,
                                   Qt::KeyboardModifiers mods) {
  if ((mods & (Qt::ShiftModifier | Qt::ControlModifier)) != 0) {
    return false;
  }
  QListWidgetItem* it = itemAt(pos);
  if (isHeader(it)) {
    return false;
  }
  const QRect box = visualItemRect(it).adjusted(2, 2, -2, -2);
  if (!mailflag::hitRect(box).contains(pos)) {
    return false;
  }
  const qint64 id = it->data(listroles::IdRole).toLongLong();
  const bool next = !it->data(listroles::FlagRole).toBool();
  it->setData(listroles::FlagRole, next);
  viewport()->update(visualItemRect(it));
  if (id > 0) {
    emit flagToggleRequested(id, next);
  }
  return true;
}

void MailListView::setFlaggedState(qint64 id, bool flagged) {
  for (int i = 0; i < count(); ++i) {
    QListWidgetItem* it = item(i);
    if (isHeader(it)) {
      continue;
    }
    if (it->data(listroles::IdRole).toLongLong() != id) {
      continue;
    }
    it->setData(listroles::FlagRole, flagged);
    viewport()->update();
    return;
  }
}
