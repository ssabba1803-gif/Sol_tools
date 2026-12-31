#pragma once

#include <QListWidget>
#include <QStringList>
#include <QVector>

#include "core/ListGrouping.h"

namespace listroles {
enum Role {
  IdRole = Qt::UserRole + 1,
  HeaderRole,
  TitleRole,
  PriorityRole,
  SenderRole,
  SubjectRole,
  SummaryRole,
  TimeRole,
  AttachRole,
  PinRole,
  ReadRole,
};
}

class MailListView : public QListWidget {
  Q_OBJECT
 public:
  explicit MailListView(QWidget* parent = nullptr);
  void setGroups(const QVector<MailGroup>& groups);
  void clearGroups();
  void selectMail(qint64 id);
  void setReadState(qint64 id, bool read);
  qint64 currentMailId() const;
  int selectableCount() const;
  QStringList sectionTitles() const;

 signals:
  void mailSelected(qint64 id);
  void mailActivated(qint64 id);  // double-click -> separate window

 private slots:
  void onCurrentChanged(QListWidgetItem* cur, QListWidgetItem* prev);
  void onItemDoubleClicked(QListWidgetItem* item);

 private:
  bool m_syncing = false;
};
