#include <QHash>

#include <algorithm>

#include "core/ListGrouping.h"

namespace {

bool senderNewerFirst(const MailRow& a, const MailRow& b) {
  if (a.pinned != b.pinned) {
    return a.pinned;
  }
  if (a.sentAt != b.sentAt) {
    return a.sentAt > b.sentAt;
  }
  return a.id > b.id;
}

QString senderKey(const MailRow& r) {
  const QString addr = r.fromAddr.trimmed().toLower();
  return addr.isEmpty() ? r.fromName.trimmed().toLower() : addr;
}

QString senderLabel(const MailRow& r) {
  const QString name = r.fromName.trimmed();
  if (name.isEmpty()) {
    const QString addr = r.fromAddr.trimmed();
    return addr.isEmpty() ? QStringLiteral("(보낸사람 없음)") : addr;
  }
  return name;
}

}  // namespace

// 보낸사람별: sender(주소 우선, 없으면 이름)로 묶고 그룹 안은 최신순.
// 그룹 제목에는 건수를 붙이고, 그룹 순서는 가장 최근 메일이 온 사람부터.
QVector<MailGroup> groupBySender(const QVector<MailRow>& rows) {
  QVector<MailGroup> groups;
  QHash<QString, int> index;
  QVector<qint64> newest;
  for (const MailRow& r : rows) {
    const QString key = senderKey(r);
    int i = index.value(key, -1);
    if (i < 0) {
      i = groups.size();
      index.insert(key, i);
      MailGroup g;
      g.title = senderLabel(r);
      groups.append(g);
      newest.append(r.sentAt);
    }
    groups[i].rows.append(r);
    if (r.sentAt > newest[i]) {
      newest[i] = r.sentAt;
    }
  }
  for (int i = 0; i < groups.size(); ++i) {
    QVector<MailRow>& gr = groups[i].rows;
    std::sort(gr.begin(), gr.end(), senderNewerFirst);
    groups[i].title = QStringLiteral("%1 · %2통")
                          .arg(groups[i].title)
                          .arg(gr.size());
  }
  QVector<int> order(groups.size());
  for (int i = 0; i < order.size(); ++i) {
    order[i] = i;
  }
  std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
    return newest[a] > newest[b];
  });
  QVector<MailGroup> out;
  for (int idx : order) {
    out.append(groups[idx]);
  }
  return out;
}
