#pragma once

#include <QWidget>

#include "core/Types.h"

class QLabel;
class QScrollArea;
class QVBoxLayout;

// Second page of the popup: currently open windows with one-click add/remove.
class RulePickerView : public QWidget {
  Q_OBJECT
 public:
  explicit RulePickerView(QWidget* parent = nullptr);
  void setCandidates(const QList<sdim::WindowCandidate>& list);
  int rowCount() const { return items_.size(); }

 signals:
  void backRequested();
  void addRequested(const sdim::WindowCandidate& candidate);
  void removeRequested(const sdim::WindowCandidate& candidate);

 private:
  void rebuild();
  void clearRows();
  QWidget* makeRow(const sdim::WindowCandidate& candidate);
  QList<sdim::WindowCandidate> items_;
  QScrollArea* scroll_ = nullptr;
  QWidget* listHost_ = nullptr;
  QVBoxLayout* listLayout_ = nullptr;
};
