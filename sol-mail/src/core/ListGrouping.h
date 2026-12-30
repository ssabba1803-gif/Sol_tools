#pragma once

#include <QString>
#include <QVector>

#include "core/MailTypes.h"

struct MailGroup {
  QString title;
  QVector<MailRow> rows;
};

// Builds section headers for the list view.
//  ByDate     : 오늘 / 어제 / 이번 주 / 이전 (newest first)
//  ByPriority : 🔴 지금 볼 것 → 🟡 대기 중 → ⚪ 참고 · 공지 → 분류 전
//  BySender   : 보낸사람(이름/주소)별 + 건수, 그룹 안은 최신순
QVector<MailGroup> groupMails(const QVector<MailRow>& rows, ListMode mode,
                              qint64 nowMs);
QVector<MailGroup> groupBySender(const QVector<MailRow>& rows);

QString priorityLabel(Priority p);
QString priorityShort(Priority p);
int priorityRank(Priority p);
