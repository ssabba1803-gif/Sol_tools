#pragma once

#include <QFrame>

class LogCard : public QFrame {
  Q_OBJECT
 public:
  LogCard(const QString& title, const QString& text, bool included,
          QWidget* parent = nullptr);
};
