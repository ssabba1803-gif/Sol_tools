#include "ui/MailListView.h"

#include <QDateTime>
#include <QMouseEvent>

#include "core/TextUtil.h"
#include "ui/MailListText.h"
#include "ui/MailListDelegate.h"

MailListView::MailListView(QWidget* parent) : QListWidget(parent) {
  setObjectName(QStringLiteral("mailList"));
  setItemDelegate(new MailListDelegate(this));
  setSelectionMode(QAbstractItemView::ExtendedSelection);
  setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
  setMouseTracking(true);
  connect(this, &QListWidget::currentItemChanged, this,
          &MailListView::onCurrentChanged);
  connect(this, &QListWidget::itemDoubleClicked, this,
          &MailListView::onItemDoubleClicked);
}

void MailListView::clearGroups() {
  m_syncing = true;
  clear();
  m_anchorRow = -1;
  m_syncing = false;
}

void MailListView::setGroups(const QVector<MailGroup>& groups) {
  m_syncing = true;
  const qint64 keep = currentMailId();
  clear();
  m_anchorRow = -1;
  for (const MailGroup& g : groups) {
    auto* head = new QListWidgetItem(this);
    head->setData(listroles::HeaderRole, true);
    head->setData(listroles::TitleRole, g.title);
    head->setFlags(Qt::NoItemFlags);
    head->setSizeHint(QSize(0, 26));
    for (const MailRow& r : g.rows) {
      auto* item = new QListWidgetItem(this);
      item->setData(listroles::IdRole, r.id);
      item->setData(listroles::PriorityRole, int(r.priority));
      item->setData(listroles::SenderRole, listtext::senderText(r));
      item->setData(listroles::SubjectRole, r.subject);
      item->setData(listroles::SummaryRole, listtext::summaryText(r));
      item->setData(listroles::TimeRole, listtext::timeText(r.sentAt));
      item->setData(listroles::AttachRole, r.hasAttach);
      item->setData(listroles::PinRole, r.pinned);
      item->setData(listroles::ReadRole, r.isRead);
      item->setData(listroles::FlagRole, r.flagged);
      item->setSizeHint(QSize(0, 68));
    }
  }
  m_syncing = false;
  if (keep > 0) selectMail(keep);
  if (currentMailId() > 0) return;
  const QVector<int> rows = selectableRows();
  if (!rows.isEmpty()) {
    selectRow(rows.first());
    return;
  }
  emit mailSelected(0);
}

void MailListView::selectMail(qint64 id) {
  if (id > 0 && currentMailId() == id && selectedCount() == 1) {
    return;
  }
  setCurrentRow(-1);
  for (int i = 0; i < count(); ++i) {
    QListWidgetItem* it = item(i);
    if (isHeader(it)) {
      continue;
    }
    if (it->data(listroles::IdRole).toLongLong() != id) {
      continue;
    }
    clearSelection();
    setCurrentRow(i);
    it->setSelected(true);
    m_anchorRow = i;
    return;
  }
  if (id <= 0) emit mailSelected(0);
}

void MailListView::selectRow(int row) {
  QListWidgetItem* it = item(row);
  if (isHeader(it)) {
    return;
  }
  clearSelection();
  setCurrentRow(row);
  it->setSelected(true);
  m_anchorRow = row;
  scrollToItem(it);
}







void MailListView::mousePressEvent(QMouseEvent* e) {
  if (e->button() == Qt::RightButton) {
    setFocus(Qt::MouseFocusReason);
    return;
  }
  const QPoint pos = e->position().toPoint();
  QListWidgetItem* it = itemAt(pos);
  const bool left = e->button() == Qt::LeftButton;
  if (left && handleFlagClick(pos, e->modifiers())) {
    setFocus(Qt::MouseFocusReason);
    return;
  }
  const bool shift = (e->modifiers() & Qt::ShiftModifier) != 0;
  if (left && shift && !isHeader(it)) {
    selectRangeTo(row(it));
    setFocus(Qt::MouseFocusReason);
    return;
  }
  QListWidget::mousePressEvent(e);
  if (left && !isHeader(it)) {
    m_anchorRow = row(it);
  }
}
