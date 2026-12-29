#pragma once

#include <QStyledItemDelegate>

class MailListDelegate : public QStyledItemDelegate {
 public:
  explicit MailListDelegate(QObject* parent = nullptr)
      : QStyledItemDelegate(parent) {}
  QSize sizeHint(const QStyleOptionViewItem& opt,
                 const QModelIndex& idx) const override;
  void paint(QPainter* p, const QStyleOptionViewItem& opt,
             const QModelIndex& idx) const override;
};
