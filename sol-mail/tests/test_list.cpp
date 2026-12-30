#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QFile>
#include <QTemporaryDir>

#include "Check.h"
#include "core/AppSettings.h"
#include "core/ListGrouping.h"

namespace {

MailRow row(qint64 id, qint64 sentAt, Priority p, bool pinned = false) {
  MailRow r;
  r.id = id;
  r.subject = QStringLiteral("메일 %1").arg(id);
  r.fromName = QStringLiteral("발신자");
  r.sentAt = sentAt;
  r.priority = p;
  r.pinned = pinned;
  return r;
}

qint64 ms(int y, int m, int d, int hh) {
  return QDateTime(QDate(y, m, d), QTime(hh, 0)).toMSecsSinceEpoch();
}

}  // namespace

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  const qint64 now = ms(2026, 12, 30, 10);  // Wednesday

  // AI 추천순: Now -> Waiting -> Info -> Unknown, newest first in each group.
  QVector<MailRow> rows;
  rows.append(row(1, now - 5 * 3600 * 1000, Priority::Info));
  rows.append(row(2, now - 1 * 3600 * 1000, Priority::Now));
  rows.append(row(3, now - 2 * 3600 * 1000, Priority::Now));
  rows.append(row(4, now - 3 * 3600 * 1000, Priority::Waiting));
  rows.append(row(5, now - 4 * 3600 * 1000, Priority::Unknown));
  rows.append(row(6, now - 6 * 3600 * 1000, Priority::Waiting, true));
  const QVector<MailGroup> ai =
      groupMails(rows, ListMode::ByPriority, now);
  CHECK(ai.size() == 4);
  CHECK(ai.at(0).title == QStringLiteral("🔴 지금 볼 것"));
  CHECK(ai.at(0).rows.size() == 2 && ai.at(0).rows.at(0).id == 2 &&
        ai.at(0).rows.at(1).id == 3);
  CHECK(ai.at(1).title == QStringLiteral("🟡 대기 중"));
  CHECK(ai.at(1).rows.at(0).id == 6);  // pinned first
  CHECK(ai.at(1).rows.at(1).id == 4);
  CHECK(ai.at(2).title == QStringLiteral("⚪ 참고 · 공지"));
  CHECK(ai.at(3).title == QStringLiteral("◌ AI 분류 전"));
  CHECK(priorityLabel(Priority::Now) == QStringLiteral("🔴 지금 볼 것"));
  CHECK(priorityShort(Priority::Waiting) == QStringLiteral("대기 중"));

  // 날짜별: 오늘 / 어제 / 이번 주 / 이전 section headers, newest first.
  QVector<MailRow> dr;
  dr.append(row(10, ms(2026, 12, 30, 9), Priority::Now));
  dr.append(row(11, ms(2026, 12, 29, 15), Priority::Waiting));
  dr.append(row(12, ms(2026, 12, 28, 8), Priority::Info));   // Monday
  dr.append(row(13, ms(2026, 12, 18, 9), Priority::Info));   // older
  dr.append(row(14, ms(2026, 12, 30, 8), Priority::Info));
  const QVector<MailGroup> date = groupMails(dr, ListMode::ByDate, now);
  CHECK(date.size() == 4);
  CHECK(date.at(0).title == QStringLiteral("오늘"));
  CHECK(date.at(0).rows.size() == 2 && date.at(0).rows.at(0).id == 10 &&
        date.at(0).rows.at(1).id == 14);
  CHECK(date.at(1).title == QStringLiteral("어제"));
  CHECK(date.at(1).rows.first().id == 11);
  CHECK(date.at(2).title == QStringLiteral("이번 주"));
  CHECK(date.at(2).rows.first().id == 12);
  CHECK(date.at(3).title == QStringLiteral("이전"));
  CHECK(date.at(3).rows.first().id == 13);
  // Empty sections are skipped.
  const QVector<MailGroup> onlyToday =
      groupMails({row(20, ms(2026, 12, 30, 1), Priority::Now)},
                 ListMode::ByDate, now);
  CHECK(onlyToday.size() == 1 &&
        onlyToday.first().title == QStringLiteral("오늘"));
  CHECK(groupMails({}, ListMode::ByPriority, now).isEmpty());
  CHECK(groupMails({}, ListMode::BySender, now).isEmpty());

  // 보낸사람별: 주소 우선으로 묶고, 그룹 안은 최신순, 제목에 건수.
  QVector<MailRow> sr;
  MailRow a = row(30, ms(2026, 12, 30, 9), Priority::Info);
  a.fromName = QStringLiteral("김철수");
  a.fromAddr = QStringLiteral("kim@corp.com");
  MailRow b = row(31, ms(2026, 12, 29, 9), Priority::Now);
  b.fromName = QStringLiteral("김철수");
  b.fromAddr = QStringLiteral("KIM@corp.com");
  MailRow c = row(32, ms(2026, 12, 30, 10), Priority::Info);
  c.fromName = QString();
  c.fromAddr = QStringLiteral("park@corp.com");
  MailRow d = row(33, ms(2026, 12, 28, 10), Priority::Info);
  d.fromName = QStringLiteral("이영희");
  d.fromAddr = QStringLiteral("lee@corp.com");
  sr << a << b << c << d;
  const QVector<MailGroup> bySender =
      groupMails(sr, ListMode::BySender, now);
  CHECK(bySender.size() == 3);
  CHECK(bySender.at(0).title == QStringLiteral("park@corp.com · 1통"));
  CHECK(bySender.at(0).rows.first().id == 32);
  CHECK(bySender.at(1).title == QStringLiteral("김철수 · 2통"));
  CHECK(bySender.at(1).rows.at(0).id == 30);
  CHECK(bySender.at(1).rows.at(1).id == 31);
  CHECK(bySender.at(2).title == QStringLiteral("이영희 · 1통"));

  // Persistence of the selected list mode + sidebar state via QSettings.
  QTemporaryDir tmp;
  const QString ini = tmp.path() + "/settings.ini";
  const AppSettings def = AppSettings::load(ini);
  CHECK(def.listMode == QStringLiteral("ai"));
  CHECK(isListModeAi(def.listMode));
  CHECK(def.sidebarOpen);
  AppSettings changed = def;
  changed.listMode = QStringLiteral("date");
  changed.sidebarOpen = false;
  CHECK(changed.save(ini));
  const AppSettings back = AppSettings::load(ini);
  CHECK(back.listMode == QStringLiteral("date"));
  CHECK(!isListModeAi(back.listMode));
  CHECK(!back.sidebarOpen);
  QFile f(ini);
  CHECK(f.open(QIODevice::ReadOnly));
  const QByteArray text = f.readAll();
  CHECK(text.contains("listMode=date"));
  CHECK(text.contains("sidebarOpen=false"));
  f.close();
  AppSettings senderMode = def;
  senderMode.listMode = QStringLiteral("sender");
  CHECK(senderMode.save(ini));
  const AppSettings backSender = AppSettings::load(ini);
  CHECK(backSender.listMode == QStringLiteral("sender"));
  CHECK(!isListModeAi(backSender.listMode));
  CHECK(listModeFromKey(backSender.listMode) == ListMode::BySender);
  CHECK(listModeKey(ListMode::BySender) == QStringLiteral("sender"));
  return finishTest("sol_list_tests");
}
