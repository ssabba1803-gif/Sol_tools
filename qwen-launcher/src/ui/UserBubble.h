#pragma once

#include <QString>
#include <QStringList>

class QPushButton;
class QWidget;

struct UserBubbleParts {
  QWidget* root = nullptr;
  QPushButton* status = nullptr;
};

UserBubbleParts makeUserBubble(const QString& text,
                               const QStringList& chips, bool queued,
                               QWidget* parent = nullptr);
