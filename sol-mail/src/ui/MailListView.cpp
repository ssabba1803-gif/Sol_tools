#include "ui/MailListView.h"

#include <QDateTime>

#include "core/TextUtil.h"
#include "ui/MailListDelegate.h"

namespace {
QString timeText(qint64 sentAt, const QDate& today) {
  const QDateTime dt = QDateTime::fromMSecsSinceEpoch(sentAt);
  return dt.date() == today ? dt.toString(QStringLiteral("HH:mm"))
                            : dt.toString(QStringLiteral("MM-dd"));
}

QString senderText(const MailRow& r) {
  if (r.folder.compare(QStringLiteral("Sent"), Qt::CaseInsensitive) == 0) {
    const QString to = r.toAddrs.section(QLatin1Char(','), 0, 0).trimmed();
    return to.isEmpty() ? QStringLiteral("보냄")
                        : QStringLiteral("보냄 · ") + to;
  }
  return r.fromName.trimmed().isEmpty() ? r.fromAddr : r.fromName;
}

QString summaryText(const MailRow& r) {
  if (!r.aiSummary.trimmed().isEmpty()) {
    return r.aiSummary;
  }
  if (!r.projectTag.trimmed().isEmpty()) {
    return QStringLiteral("#") + r.projectTag;
  }
  return priorityShort(r.priority);
}

}  // namespace
MailListView::MailListView(QWidget* parent) : QListWidget(parent) {
  setObjectName(QStringLiteral("mailList"));
  setItemDelegate(new MailListDelegate(this));
  setSelectionMode(QAbstractItemView::SingleSelection);
  setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
  setMouseTracking(true);
  connect(this, &QListWidget::currentItemChanged, this,
          &MailListView::onCurrentChanged);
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
  const QDate today = QDate::currentDate();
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
      item->setData(listroles::SenderRole, senderText(r));
      item->setData(listroles::SubjectRole, r.subject);
      item->setData(listroles::SummaryRole, summaryText(r));
      item->setData(listroles::TimeRole, timeText(r.sentAt, today));
      item->setData(listroles::AttachRole, r.hasAttach);
      item->setData(listroles::PinRole, r.pinned);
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
