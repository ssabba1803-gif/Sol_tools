#pragma once

#include <QFrame>

#include "core/CommandPlanner.h"

class QLabel;
class QPushButton;

class ConfirmCard : public QFrame {
  Q_OBJECT
 public:
  explicit ConfirmCard(const CommandPlan& plan, QWidget* parent = nullptr);
  CommandPlan plan() const { return m_plan; }

 signals:
  void runClicked(CommandPlan plan);
  void cancelClicked();

 private slots:
  void onRun();
  void onCancel();

 private:
  CommandPlan m_plan;
  QPushButton* m_run = nullptr;
  QPushButton* m_cancel = nullptr;
  QLabel* m_note = nullptr;
};
