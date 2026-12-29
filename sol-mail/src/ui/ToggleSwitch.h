#pragma once

#include <QAbstractButton>

class ToggleSwitch : public QAbstractButton {
  Q_OBJECT
 public:
  explicit ToggleSwitch(QWidget* parent = nullptr);
  QSize sizeHint() const override { return QSize(46, 26); }

 protected:
  void paintEvent(QPaintEvent* event) override;
};
