#include "core/AiChatAction.h"

namespace aichat {

QString confirmText(const QString& name, const QString& arg) {
  if (name == QStringLiteral("flag")) {
    return QStringLiteral("선택한 메일을 고정(★)합니다.");
  }
  if (name == QStringLiteral("unflag")) {
    return QStringLiteral("선택한 메일의 고정을 해제합니다.");
  }
  if (name == QStringLiteral("mark_read")) {
    return QStringLiteral("선택한 메일을 읽음으로 표시합니다.");
  }
  if (name == QStringLiteral("mark_unread")) {
    return QStringLiteral("선택한 메일을 안 읽음으로 표시합니다.");
  }
  if (name == QStringLiteral("search")) {
    return QStringLiteral("메일 검색 실행: \"%1\"").arg(arg);
  }
  if (name == QStringLiteral("reschedule_backup")) {
    return QStringLiteral("백업 일정 변경: %1").arg(arg);
  }
  if (name == QStringLiteral("reclassify")) {
    return QStringLiteral("AI 분류를 다시 실행합니다 (분류 전 메일 대상).");
  }
  if (name == QStringLiteral("suggest_cleanup")) {
    return QStringLiteral("정리 후보 스캔을 실행합니다.");
  }
  return QString();
}

namespace {
QString allowedArgProblem(const QString& name, const QString& arg) {
  if (name == QStringLiteral("search") && arg.trimmed().isEmpty()) {
    return QStringLiteral("검색어가 비어 있습니다.");
  }
  if (name == QStringLiteral("reschedule_backup") &&
      arg.trimmed().isEmpty()) {
    return QStringLiteral("일정 문구가 비어 있습니다.");
  }
  return QString();
}
}  // namespace

QString blockReason(const QString& name, const QString& arg) {
  if (isAllowed(name)) {
    return allowedArgProblem(name, arg);
  }
  const QString n = name.toLower();
  const bool dangerous =
      n.contains(QStringLiteral("send")) ||
      n.contains(QStringLiteral("delete")) ||
      n.contains(QStringLiteral("remove")) ||
      n.contains(QStringLiteral("exec")) ||
      n.contains(QStringLiteral("shell")) ||
      n.contains(QStringLiteral("system")) ||
      n.contains(QStringLiteral("cmd")) ||
      n.contains(QStringLiteral("run"));
  if (dangerous) {
    return QStringLiteral("발송·삭제·시스템 명령은 실행할 수 없습니다: %1")
        .arg(name);
  }
  return QStringLiteral("허용 목록에 없는 명령이라 실행할 수 없습니다: %1")
      .arg(name);
}

bool isMailAction(const QString& name) {
  return name == QStringLiteral("flag") || name == QStringLiteral("unflag") ||
         name == QStringLiteral("mark_read") ||
         name == QStringLiteral("mark_unread");
}

QString scopeNote(const QString& name) {
  if (isMailAction(name)) {
    return QStringLiteral("로컬 DB만 변경 (Outlook 원본 무변경)");
  }
  if (name == QStringLiteral("search")) {
    return QStringLiteral("메인 목록 검색 결과만 갱신 (메일 변경 없음)");
  }
  if (name == QStringLiteral("reschedule_backup")) {
    return QStringLiteral("Sol Mail 백업 일정만 변경 (Outlook 원본 무변경)");
  }
  if (name == QStringLiteral("reclassify")) {
    return QStringLiteral("로컬 DB AI 분류만 갱신 (Outlook 원본 무변경)");
  }
  if (name == QStringLiteral("suggest_cleanup")) {
    return QStringLiteral("정리 후보 목록만 갱신 — 삭제 없음");
  }
  return QString();
}

AiChatAction localSearchAction(const QString& userText) {
  const QString t = userText.trimmed();
  const QStringList prefixes{QStringLiteral("검색:"), QStringLiteral("검색 "),
                             QStringLiteral("찾기:"), QStringLiteral("찾기 "),
                             QStringLiteral("/search "),
                             QStringLiteral("search ")};
  for (const QString& p : prefixes) {
    if (!t.startsWith(p, Qt::CaseInsensitive)) {
      continue;
    }
    const QString q = t.mid(int(p.size())).trimmed();
    if (!q.isEmpty()) {
      return makeAction(QStringLiteral("search"), q);
    }
  }
  return AiChatAction();
}

}  // namespace aichat
