#include "ui/MailListView.h"

#include <QDateTime>

#include "core/TextUtil.h"
#include "ui/MailListText.h"
#include "ui/MailListDelegate.h"

MailListView::MailListView(QWidget* parent) : QListWidget(parent) {
  setObjectName(QStringLiteral("mailList"));
  setItemDelegate(new MailListDelegate(this));
  setSelectionMode(QAbstractItemView::SingleSelection);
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
  m_syncing = false;
}

void MailListView::setGroups(const QVector<MailGroup>& groups) {
  m_syncing = true;
  const qint64 keep = currentMailId();
  clear();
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
      item->setSizeHint(QSize(0, 68));
    }
  }
  m_syncing = false;
  if (keep > 0) selectMail(keep);
  if (currentMailId() > 0) return;
  for (int i = 0; i < count(); ++i) {
    QListWidgetItem* it = item(i);
    if (!it->data(listroles::HeaderRole).toBool()) {
      setCurrentRow(i);
      return;
    }
  }
  emit mailSelected(0);
}

void MailListView::selectMail(qint64 id) {
  if (id > 0 && currentMailId() == id) {
    return;
  }
  setCurrentRow(-1);
  for (int i = 0; i < count(); ++i) {
    QListWidgetItem* it = item(i);
    if (it->data(listroles::HeaderRole).toBool()) {
      continue;
    }
    if (it->data(listroles::IdRole).toLongLong() == id) {
      setCurrentItem(it);
      return;
    }
  }
  if (id <= 0) emit mailSelected(0);
}

void MailListView::setReadState(qint64 id, bool read) {
  for (int i = 0; i < count(); ++i) {
    QListWidgetItem* it = item(i);
    if (it->data(listroles::HeaderRole).toBool()) {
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
  if (!it || it->data(listroles::HeaderRole).toBool()) {
    return 0;
  }
  return it->data(listroles::IdRole).toLongLong();
}

int MailListView::selectableCount() const {
  int n = 0;
  for (int i = 0; i < count(); ++i) {
    if (!item(i)->data(listroles::HeaderRole).toBool()) {
      ++n;
    }
  }
  return n;
}

QStringList MailListView::sectionTitles() const {
  QStringList out;
  for (int i = 0; i < count(); ++i) {
    QListWidgetItem* it = item(i);
    if (it->data(listroles::HeaderRole).toBool()) {
      out.append(it->data(listroles::TitleRole).toString());
    }
  }
  return out;
}

void MailListView::onCurrentChanged(QListWidgetItem* cur,
                                    QListWidgetItem* prev) {
  Q_UNUSED(prev);
  if (m_syncing || !cur) return;
  if (cur->data(listroles::HeaderRole).toBool()) return;
  emit mailSelected(cur->data(listroles::IdRole).toLongLong());
}

void MailListView::onItemDoubleClicked(QListWidgetItem* item) {
  if (!item || item->data(listroles::HeaderRole).toBool()) {
    return;
  }
  const qint64 id = item->data(listroles::IdRole).toLongLong();
  if (id > 0) {
    emit mailActivated(id);
  }
}
