#pragma once

#include <QDialog>
#include <QVector>

#include "core/MailTypes.h"

class QLabel;
class QVBoxLayout;
class QWidget;

// Monday cleanup briefing: shows scan candidates only. Nothing is deleted
// or compressed until the user presses the per-item button.
class CleanupDialog : public QDialog {
  Q_OBJECT
 public:
  explicit CleanupDialog(QWidget* parent = nullptr);
  void setCandidates(const QVector<CleanupCandidate>& cands);
  int cardCount() const { return int(m_cards.size()); }

 signals:
  void applyRequested(qint64 candidateId);
  void dismissRequested(qint64 candidateId);

 private:
  void clearCards();
  QLabel* m_summary = nullptr;
  QVBoxLayout* m_listLayout = nullptr;
  QVector<QWidget*> m_cards;
};
