#include "core/CleanupService.h"

#include <QDateTime>

#include "core/TextUtil.h"

namespace {

const qint64 kDayMs = 24LL * 3600 * 1000;

bool looksAuto(const MailRow& r) {
  static const QStringList fromKeys = {
      QStringLiteral("noreply"), QStringLiteral("no-reply"),
      QStringLiteral("donotreply"), QStringLiteral("notification"),
      QStringLiteral("newsletter")};
  static const QStringList subjKeys = {
      QStringLiteral("[공지]"), QStringLiteral("[알림]"),
      QStringLiteral("공지"), QStringLiteral("뉴스레터"),
      QStringLiteral("알림")};
  const QString from = r.fromAddr.toLower();
  for (const QString& k : fromKeys) {
    if (from.contains(k)) return true;
  }
  for (const QString& k : subjKeys) {
    if (r.subject.contains(k)) return true;
  }
  return false;
}

QString dateText(qint64 ms) {
  return QDateTime::fromMSecsSinceEpoch(ms)
      .toString(QStringLiteral("yyyy-MM-dd"));
}

QString senderOf(const MailRow& r) {
  return r.fromName.trimmed().isEmpty() ? r.fromAddr : r.fromName;
}

CleanupCandidate oldNotification(const MailRow& r) {
  CleanupCandidate c;
  c.kind = QStringLiteral("old_notification");
  c.title = QStringLiteral("[오래된 알림] ") + textutil::excerpt(r.subject, 40);
  c.detail = QStringLiteral("90일 이상 지난 참고·공지 메일 · %1 · %2")
                 .arg(senderOf(r), dateText(r.sentAt));
  c.mailIds = {r.id};
  c.bytes = r.sizeBytes;
  c.action = QStringLiteral("delete");
  return c;
}

CleanupCandidate dupCandidate(const AttachmentGroup& g, qint64 cutoffMs) {
  CleanupCandidate c;
  QVector<qint64> ids;
  qint64 bytes = 0;
  for (int i = 1; i < g.mails.size(); ++i) {
    const MailRow& m = g.mails.at(i);
    if (m.sentAt >= cutoffMs) continue;
    ids.append(m.id);
    bytes += m.sizeBytes;
  }
  if (ids.isEmpty()) return c;
  c.kind = QStringLiteral("duplicate_attachment");
  c.title = QStringLiteral("[중복 첨부] ") + textutil::excerpt(g.name, 36) +
            QStringLiteral(" · 메일 %1개").arg(g.mails.size());
  c.detail = QStringLiteral("같은 파일이 여러 메일에 연결됨 — 오래된 사본 "
                            "%1개 정리 (최신 메일 유지)").arg(ids.size());
  c.mailIds = ids;
  c.sha256 = g.sha256;
  c.bytes = bytes;
  c.action = QStringLiteral("delete");
  return c;
}
CleanupCandidate largeCandidate(const AttachmentGroup& g) {
  CleanupCandidate c;
  c.kind = QStringLiteral("large_attachment");
  c.title = QStringLiteral("[대용량 첨부] ") + textutil::excerpt(g.name, 36) +
            QStringLiteral(" (%1)").arg(textutil::humanSize(g.sizeBytes));
  c.detail = QStringLiteral("30일 이상 지난 5MB 이상 첨부 — 압축(.gz) 제안");
  c.sha256 = g.sha256;
  c.bytes = g.sizeBytes;
  c.action = QStringLiteral("compress");
  for (const MailRow& m : g.mails) c.mailIds.append(m.id);
  return c;
}
}  // namespace

QVector<CleanupCandidate> CleanupService::scan(qint64 nowMs) {
  const qint64 now = nowMs > 0 ? nowMs : QDateTime::currentMSecsSinceEpoch();
  QVector<CleanupCandidate> out;
  QVector<qint64> claimed;
  const QVector<MailRow> oldRows =
      m_db.rowsOlderThan(now - cleanup::kOldNotificationDays * kDayMs);
  for (const MailRow& r : oldRows) {
    if (r.priority != Priority::Info || !looksAuto(r)) continue;
    out.append(oldNotification(r));
    claimed.append(r.id);
  }
  const qint64 dupCutoff = now - cleanup::kDuplicateDays * kDayMs;
  for (const AttachmentGroup& g : m_db.duplicateAttachmentGroups()) {
    const CleanupCandidate c = dupCandidate(g, dupCutoff);
    if (!c.kind.isEmpty()) out.append(c);
  }
  const qint64 largeCut =
      now - cleanup::kLargeAttachmentDays * kDayMs;
  for (const AttachmentGroup& g :
       m_db.largeAttachmentGroups(cleanup::kLargeAttachmentBytes,
                                  largeCut)) {
    out.append(largeCandidate(g));
  }
  const QVector<MailRow> verRows =
      m_db.rowsOlderThan(now - cleanup::kOldVersionDays * kDayMs);
  QHash<QString, QVector<MailRow>> threads;
  QStringList order;
  for (const MailRow& r : verRows) {
    if (claimed.contains(r.id)) continue;
    const QString key = textutil::normalizeSubject(r.subject) +
                        QLatin1Char('|') + r.fromAddr.toLower();
    if (!threads.contains(key)) order.append(key);
    threads[key].append(r);
  }
  for (const QString& key : order) {
    QVector<MailRow>& group = threads[key];
    if (group.size() < cleanup::kOldVersionMinCount) continue;
    std::sort(group.begin(), group.end(),
              [](const MailRow& a, const MailRow& b) {
                return a.sentAt > b.sentAt;
              });
    CleanupCandidate c;
    c.kind = QStringLiteral("old_version");
    c.action = QStringLiteral("delete");
    qint64 bytes = 0;
    for (int i = cleanup::kOldVersionKeep; i < group.size(); ++i) {
      c.mailIds.append(group.at(i).id);
      bytes += group.at(i).sizeBytes;
    }
    c.bytes = bytes;
    c.title = QStringLiteral("[구버전 메일] ") +
              textutil::excerpt(group.first().subject, 36) +
              QStringLiteral(" · %1건 중 오래된 %2건")
                  .arg(group.size()).arg(c.mailIds.size());
    c.detail = QStringLiteral("같은 제목 메일 반복 — 최신 %1건만 유지 제안")
                   .arg(cleanup::kOldVersionKeep);
    out.append(c);
  }
  std::sort(out.begin(), out.end(),
            [](const CleanupCandidate& a, const CleanupCandidate& b) {
              return a.bytes > b.bytes;
            });
  return out;
}
