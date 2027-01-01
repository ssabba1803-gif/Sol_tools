#include "ui/AiChatDrawer.h"

#include <QString>

void AiChatDrawer::setTargetState(const QString& target, bool flagged,
                                  bool read, const QVector<qint64>& ids) {
  m_target = target.trimmed();
  m_targetFlagged = flagged;
  m_targetRead = read;
  m_targetIds = ids;
}

QString AiChatDrawer::cardTarget(const QString& name,
                                 const QString& arg) const {
  if (aichat::isMailAction(name)) {
    const QString target = m_ask.valid ? m_ask.target : m_target;
    return target.isEmpty() ? QStringLiteral("선택된 메일 없음") : target;
  }
  if (name == QStringLiteral("search")) {
    return QStringLiteral("메일 목록 검색 \"%1\"").arg(arg);
  }
  if (name == QStringLiteral("reschedule_backup")) {
    return QStringLiteral("자동 백업 스케줄 (Sol Mail)");
  }
  if (name == QStringLiteral("reclassify")) {
    return QStringLiteral("분류 전 메일");
  }
  if (name == QStringLiteral("suggest_cleanup")) {
    return QStringLiteral("첨부 정리 후보 스캔");
  }
  return QString();
}

QString AiChatDrawer::cardChange(const QString& name,
                                 const QString& arg) const {
  const bool flagged = m_ask.valid ? m_ask.flagged : m_targetFlagged;
  const bool read = m_ask.valid ? m_ask.read : m_targetRead;
  if (name == QStringLiteral("flag")) {
    return QStringLiteral("고정: %1 → 켜짐")
        .arg(flagged ? QStringLiteral("켜짐") : QStringLiteral("꺼짐"));
  }
  if (name == QStringLiteral("unflag")) {
    return QStringLiteral("고정: %1 → 꺼짐")
        .arg(flagged ? QStringLiteral("켜짐") : QStringLiteral("꺼짐"));
  }
  if (name == QStringLiteral("mark_read")) {
    return QStringLiteral("읽음 상태: %1 → 읽음")
        .arg(read ? QStringLiteral("읽음") : QStringLiteral("안 읽음"));
  }
  if (name == QStringLiteral("mark_unread")) {
    return QStringLiteral("읽음 상태: %1 → 안 읽음")
        .arg(read ? QStringLiteral("읽음") : QStringLiteral("안 읽음"));
  }
  if (name == QStringLiteral("search")) {
    return QStringLiteral("검색어: \"%1\" 로 목록 이동").arg(arg);
  }
  if (name == QStringLiteral("reschedule_backup")) {
    return QStringLiteral("백업 일정: \"%1\" 문장 적용").arg(arg);
  }
  if (name == QStringLiteral("reclassify")) {
    return QStringLiteral("분류 상태: 분류 전 메일 → AI 분류 요청");
  }
  if (name == QStringLiteral("suggest_cleanup")) {
    return QStringLiteral("정리 후보: 새로 스캔 (삭제 없음)");
  }
  return QString();
}
