#include "ui/MailListText.h"

#include <QDateTime>

#include "core/ListGrouping.h"

namespace listtext {

// Both date and time are always shown, as the user asked ("날짜 시간도
// 표기"): 12-31 13:07. No year keeps it readable in the narrow list pane.
QString timeText(qint64 sentAt) {
  const QDateTime dt = QDateTime::fromMSecsSinceEpoch(sentAt);
  return dt.toString(QStringLiteral("MM-dd HH:mm"));
}

QString senderText(const MailRow& r) {
  if (r.folder.compare(QStringLiteral("Sent"), Qt::CaseInsensitive) == 0) {
    const QString to = r.toAddrs.section(QLatin1Char(','), 0, 0).trimmed();
    return to.isEmpty() ? QStringLiteral("보냄")
                        : QStringLiteral("보냄 · ") + to;
  }
  return r.fromName.trimmed().isEmpty() ? r.fromAddr : r.fromName;
}

// Unclassified mails show no "분류 전" badge: only a real AI summary or
// project tag is worth the third line.
QString summaryText(const MailRow& r) {
  if (!r.aiSummary.trimmed().isEmpty()) {
    return r.aiSummary;
  }
  if (!r.projectTag.trimmed().isEmpty()) {
    return QStringLiteral("#") + r.projectTag;
  }
  if (r.priority == Priority::Unknown) {
    return QString();
  }
  return priorityShort(r.priority);
}


}  // namespace listtext
