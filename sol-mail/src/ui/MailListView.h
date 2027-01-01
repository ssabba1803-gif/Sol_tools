#pragma once

#include <QListWidget>
#include <QStringList>
#include <QVector>

#include "core/ListGrouping.h"

class QKeyEvent;
class QMouseEvent;
class QPoint;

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
  FlagRole,
};
}

// v1.4: Outlook-style list — ExtendedSelection (Ctrl+click toggle, Shift+click
// range, Ctrl+A all), Delete/Shift+Delete, Enter popup, Home/End/PgUp/PgDn.
class MailListView : public QListWidget {
  Q_OBJECT
 public:
  explicit MailListView(QWidget* parent = nullptr);
  void setGroups(const QVector<MailGroup>& groups);
  void clearGroups();
  void selectMail(qint64 id);
  void selectRow(int row);
  void setReadState(qint64 id, bool read);
  void setFlaggedState(qint64 id, bool flagged);
  qint64 currentMailId() const;
  int selectableCount() const;
  int selectedCount() const;
  QVector<qint64> selectedMailIds() const;
  QStringList sectionTitles() const;

 signals:
  void mailSelected(qint64 id);
  void mailActivated(qint64 id);  // double-click / Enter -> separate window
  void deleteRequested(const QVector<qint64>& ids, bool permanent);
  void flagToggleRequested(qint64 id, bool flag);

 protected:
  void keyPressEvent(QKeyEvent* e) override;
  void mousePressEvent(QMouseEvent* e) override;

 private slots:
  void onCurrentChanged(QListWidgetItem* cur, QListWidgetItem* prev);
  void onItemDoubleClicked(QListWidgetItem* item);

 private:
  bool isHeader(QListWidgetItem* it) const;
  bool handleFlagClick(const QPoint& pos, Qt::KeyboardModifiers mods);
  QVector<int> selectableRows() const;
  void setCurrentOnly(int row);
  void selectRangeTo(int row);
  void selectAllMails();
  void navigateTo(Qt::Key key, bool extend);
  void onEnterPressed();
  void onDeletePressed(bool permanent);
  bool m_syncing = false;
  int m_anchorRow = -1;
};
