#include "ui/MailListDelegate.h"

#include <QFontMetrics>
#include <QPainter>

#include "ui/MailListColors.h"
#include "ui/MailListFlag.h"
#include "ui/MailListView.h"

namespace {

QColor dotColor(int priority) {
  if (priority == 0) {
    return QColor(QStringLiteral("#EF4444"));
  }
  if (priority == 1) {
    return QColor(QStringLiteral("#F59E0B"));
  }
  if (priority == 2) {
    return QColor(QStringLiteral("#9C9CB0"));
  }
  return QColor(QStringLiteral("#55555F"));
}

}  // namespace

QSize MailListDelegate::sizeHint(const QStyleOptionViewItem& opt,
                                 const QModelIndex& idx) const {
  Q_UNUSED(opt);
  const bool header = idx.data(listroles::HeaderRole).toBool();
  return QSize(0, header ? 26 : 68);
}

void MailListDelegate::paint(QPainter* p, const QStyleOptionViewItem& opt,
                             const QModelIndex& idx) const {
  p->save();
  p->setRenderHint(QPainter::Antialiasing, true);
  const QRect r = opt.rect;
  if (idx.data(listroles::HeaderRole).toBool()) {
    p->fillRect(r, QColor(QStringLiteral("#26262B")));
    QFont hf = opt.font;
    hf.setPixelSize(11);
    hf.setBold(true);
    p->setFont(hf);
    p->setPen(QColor(QStringLiteral("#9C9CB0")));
    const QRect tr = r.adjusted(8, 4, -8, 0);
    p->drawText(tr, Qt::AlignLeft | Qt::AlignVCenter,
                idx.data(listroles::TitleRole).toString());
    p->restore();
    return;
  }
  const bool sel = (opt.state & QStyle::State_Selected) != 0;
  const bool hover = (opt.state & QStyle::State_MouseOver) != 0;
  const bool read = idx.data(listroles::ReadRole).toBool();
  const QRect box = r.adjusted(2, 2, -2, -2);
  if (sel) {
    p->setPen(QPen(QColor(QStringLiteral("#8B5CF6")), 1));
    p->setBrush(QColor(QStringLiteral("#3A3A44")));
  } else if (hover) {
    p->setPen(Qt::NoPen);
    p->setBrush(QColor(QStringLiteral("#32323A")));
  } else {
    p->setPen(Qt::NoPen);
    p->setBrush(QColor(read ? QStringLiteral("#232328")
                            : QStringLiteral("#26262B")));
  }
  p->drawRoundedRect(box, 10, 10);
  const MailRowColors col = mailRowColors(read, sel);
  QColor dot = dotColor(idx.data(listroles::PriorityRole).toInt());
  if (read && !sel) {
    dot = dot.darker(150);
  }
  p->setPen(Qt::NoPen);
  p->setBrush(dot);
  p->drawEllipse(QPointF(box.left() + 15, box.top() + 17), 4, 4);

  QFont sf = opt.font;
  sf.setPixelSize(13);
  sf.setBold(col.boldSender);
  const QFontMetrics fmS(sf);
  QFont tf = opt.font;
  tf.setPixelSize(10);
  const QFontMetrics fmT(tf);
  const QString time = idx.data(listroles::TimeRole).toString();
  const int timeW = fmT.horizontalAdvance(time);
  const QRect l1(box.left() + 27, box.top() + 6,
                 box.width() - 27 - timeW - 16, 20);
  p->setFont(sf);
  p->setPen(col.sender);
  p->drawText(l1, Qt::AlignLeft | Qt::AlignVCenter,
              fmS.elidedText(idx.data(listroles::SenderRole).toString(),
                             Qt::ElideRight, l1.width()));
  p->setFont(tf);
  p->setPen(col.time);
  p->drawText(QRect(box.right() - timeW - 12, box.top() + 6, timeW, 20),
              Qt::AlignRight | Qt::AlignVCenter, time);

  QFont subf = opt.font;
  subf.setPixelSize(12);
  const QFontMetrics fmSub(subf);
  p->setFont(subf);
  p->setPen(col.subject);
  const QRect l2(box.left() + 12, box.top() + 26, box.width() - 24, 18);
  p->drawText(l2, Qt::AlignLeft | Qt::AlignVCenter,
              fmSub.elidedText(idx.data(listroles::SubjectRole).toString(),
                               Qt::ElideRight, l2.width()));

  QFont xf = opt.font;
  xf.setPixelSize(11);
  const QFontMetrics fmX(xf);
  p->setFont(xf);
  p->setPen(col.summary);
  QString line3 = idx.data(listroles::SummaryRole).toString();
  if (idx.data(listroles::PinRole).toBool()) {
    line3 = QStringLiteral("📌 ") + line3;
  }
  if (idx.data(listroles::AttachRole).toBool()) {
    line3 = QStringLiteral("📎 ") + line3;
  }
  const QRect l3(box.left() + 12, box.top() + 45, box.width() - 46, 16);
  p->drawText(l3, Qt::AlignLeft | Qt::AlignVCenter,
              fmX.elidedText(line3, Qt::ElideRight, l3.width()));
  mailflag::paint(p, box, idx.data(listroles::FlagRole).toBool(), hover);
  p->restore();
}
