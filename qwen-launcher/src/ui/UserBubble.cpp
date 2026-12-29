#include "ui/UserBubble.h"

#include <QFontMetrics>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

UserBubbleParts makeUserBubble(const QString& text,
                               const QStringList& chips, bool queued,
                               QWidget* parent) {
  Q_UNUSED(queued);
  UserBubbleParts parts;
  auto* root = new QWidget(parent);
  parts.root = root;
  auto* lay = new QVBoxLayout(root);
  lay->setContentsMargins(70, 3, 14, 3);
  lay->setSpacing(3);

  auto* bubble = new QLabel(text, root);
  bubble->setObjectName(QStringLiteral("userBubble"));
  bubble->setWordWrap(true);
  bubble->setTextFormat(Qt::PlainText);
  bubble->setTextInteractionFlags(Qt::TextSelectableByMouse);
  bubble->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
  QFont f = bubble->font();
  f.setPixelSize(13);
  const int kMax = 620;
  const int kPad = 32;
  const QRect br = QFontMetrics(f).boundingRect(
      QRect(0, 0, kMax - kPad, 4000), Qt::TextWordWrap, text);
  bubble->setFixedWidth(qBound(60, br.width() + kPad, kMax));
  lay->addWidget(bubble, 0, Qt::AlignRight);

  for (const QString& c : chips) {
    auto* pill = new QLabel(c, root);
    pill->setObjectName(QStringLiteral("userAttach"));
    pill->setMaximumWidth(620);
    lay->addWidget(pill, 0, Qt::AlignRight);
  }

  auto* status = new QPushButton(root);
  status->setObjectName(QStringLiteral("deliveryStatus"));
  status->setCursor(Qt::PointingHandCursor);
  status->setFocusPolicy(Qt::NoFocus);
  status->setFlat(true);
  status->setToolTip(QStringLiteral("전송 상태 · 실패 시 클릭해서 재시도"));
  parts.status = status;
  lay->addWidget(status, 0, Qt::AlignRight);
  return parts;
}
