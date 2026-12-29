#include "ui/LogCard.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QVBoxLayout>

LogCard::LogCard(const QString& title, const QString& text, bool included,
                 QWidget* parent)
    : QFrame(parent) {
  setObjectName(QStringLiteral("logCard"));
  setAttribute(Qt::WA_StyledBackground, true);
  auto* lay = new QVBoxLayout(this);
  lay->setContentsMargins(12, 8, 12, 9);
  lay->setSpacing(6);

  auto* top = new QHBoxLayout();
  top->setContentsMargins(0, 0, 0, 0);
  auto* t = new QLabel(QStringLiteral("▤ ") + title, this);
  t->setObjectName(QStringLiteral("cardTitle"));
  top->addWidget(t);
  top->addStretch(1);
  auto* badge = new QLabel(included
                               ? QStringLiteral("자동 발췌 · Qwen 전송 포함")
                               : QStringLiteral("자동 발췌 · 미리보기"),
                           this);
  badge->setObjectName(QStringLiteral("cardBadge"));
  top->addWidget(badge);
  lay->addLayout(top);

  auto* view = new QPlainTextEdit(this);
  view->setObjectName(QStringLiteral("logText"));
  view->setReadOnly(true);
  view->setLineWrapMode(QPlainTextEdit::WidgetWidth);
  view->setPlainText(text.left(3000));
  const int lines = qMin(10, int(text.count(QLatin1Char('\n'))) + 1);
  view->setFixedHeight(20 + lines * 17);
  lay->addWidget(view);
}
