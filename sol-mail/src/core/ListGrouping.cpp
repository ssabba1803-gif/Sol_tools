#include "core/ListGrouping.h"

#include <QDate>
#include <QDateTime>

namespace {

bool newerFirst(const MailRow& a, const MailRow& b) {
  if (a.pinned != b.pinned) {
    return a.pinned;
  }
  if (a.sentAt != b.sentAt) {
    return a.sentAt > b.sentAt;
  }
  return a.id > b.id;
}

int dateSection(qint64 sentAt, const QDate& today) {
  const QDate d = QDateTime::fromMSecsSinceEpoch(sentAt).date();
  if (d >= today) {
    return 0;
  }
  if (d == today.addDays(-1)) {
    return 1;
  }
  const QDate weekStart = today.addDays(-(today.dayOfWeek() - 1));
  if (d >= weekStart) {
    return 2;
  }
  return 3;
}

QVector<MailGroup> groupByDate(const QVector<MailRow>& rows, qint64 nowMs) {
  QVector<MailGroup> groups;
  const QDate today = QDateTime::fromMSecsSinceEpoch(nowMs).date();
  const QString titles[4] = {QStringLiteral("오늘"), QStringLiteral("어제"),
                             QStringLiteral("이번 주"), QStringLiteral("이전")};
  QVector<MailRow> buckets[4];
  for (const MailRow& r : rows) {
    buckets[dateSection(r.sentAt, today)].append(r);
  }
  for (int i = 0; i < 4; ++i) {
    if (buckets[i].isEmpty()) {
      continue;
    }
    std::sort(buckets[i].begin(), buckets[i].end(), newerFirst);
    MailGroup g;
    g.title = titles[i];
    g.rows = buckets[i];
    groups.append(g);
  }
  return groups;
}

QVector<MailGroup> groupByPriority(const QVector<MailRow>& rows) {
  QVector<MailGroup> groups;
  QVector<MailRow> buckets[4];
  for (const MailRow& r : rows) {
    buckets[priorityRank(r.priority)].append(r);
  }
  const Priority order[4] = {Priority::Now, Priority::Waiting, Priority::Info,
                             Priority::Unknown};
  for (int i = 0; i < 4; ++i) {
    if (buckets[i].isEmpty()) {
      continue;
    }
    std::sort(buckets[i].begin(), buckets[i].end(), newerFirst);
    MailGroup g;
    g.title = priorityLabel(order[i]);
    g.rows = buckets[i];
    groups.append(g);
  }
  return groups;
}

}  // namespace

QString priorityLabel(Priority p) {
  if (p == Priority::Now) {
    return QStringLiteral("🔴 지금 볼 것");
  }
  if (p == Priority::Waiting) {
    return QStringLiteral("🟡 대기 중");
  }
  if (p == Priority::Info) {
    return QStringLiteral("⚪ 참고 · 공지");
  }
  return QStringLiteral("◌ AI 분류 전");
}

QString priorityShort(Priority p) {
  if (p == Priority::Now) {
    return QStringLiteral("지금 볼 것");
  }
  if (p == Priority::Waiting) {
    return QStringLiteral("대기 중");
  }
  if (p == Priority::Info) {
    return QStringLiteral("참고 · 공지");
  }
  return QStringLiteral("분류 전");
}

int priorityRank(Priority p) {
  if (p == Priority::Unknown) {
    return 3;
  }
  return int(p);
}

QVector<MailGroup> groupMails(const QVector<MailRow>& rows, ListMode mode,
                              qint64 nowMs) {
  if (mode == ListMode::ByDate) {
    return groupByDate(rows, nowMs);
  }
  if (mode == ListMode::BySender) {
    return groupBySender(rows);
  }
  return groupByPriority(rows);
}
