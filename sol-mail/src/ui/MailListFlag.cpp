#include "ui/MailListFlag.h"

#include <QColor>
#include <QFont>
#include <QPainter>

namespace mailflag {

QRect hitRect(const QRect& box) {
  return QRect(box.right() - 22, box.top() + 43, 20, 19);
}

void paint(QPainter* p, const QRect& box, bool flagged, bool hover) {
  if (!flagged && !hover) {
    return;
  }
  QFont f = p->font();
  f.setPixelSize(13);
  p->setFont(f);
  p->setPen(QColor(flagged ? QStringLiteral("#A78BFA")
                           : QStringLiteral("#6E6E82")));
  p->drawText(hitRect(box), Qt::AlignCenter,
              flagged ? QStringLiteral("★") : QStringLiteral("☆"));
}

}  // namespace mailflag
