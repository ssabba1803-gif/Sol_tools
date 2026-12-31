#include "core/AiPrompts.h"

#include <QDateTime>

#include "core/TextUtil.h"

namespace aiprompts {

QString classifySystem() {
  return QStringLiteral(
      "당신은 사내 업무 메일을 분류하는 비서입니다. 반드시 JSON 객체 하나만 "
      "출력하세요. 설명 문장이나 코드펜스 없이 다음 형식만 출력합니다:\n"
      "{\"priority\":\"now|waiting|info\",\"summary\":\"한 줄 요약\","
      "\"project\":\"프로젝트 태그 또는 빈 문자열\"}\n"
      "- now: 지금 바로 확인/회신/조치가 필요(마감 임박, 장애, 승인 요청)\n"
      "- waiting: 회신을 기다리거나 나중에 확인할 일\n"
      "- info: 참고/공지/자동 알림\n"
      "summary는 한국어 40자 이내 한 문장, project는 짧은 영문/한글 태그입니다.");
}

QString excerptForAi(const MailDetail& detail, int maxChars) {
  QString text = detail.bodyText.trimmed();
  if (text.isEmpty()) {
    text = textutil::htmlToPlainText(detail.bodyHtml);
  }
  text = text.simplified();
  if (text.size() > maxChars) {
    text = text.left(maxChars) + QStringLiteral(" …");
  }
  return text;
}

QString classifyUser(const MailDetail& detail) {
  const MailRow& r = detail.row;
  QStringList attachNames;
  for (const AttachmentRow& a : detail.attachments) {
    if (!a.isInline) {
      attachNames.append(a.name);
    }
  }
  const QString date =
      QDateTime::fromMSecsSinceEpoch(r.sentAt > 0 ? r.sentAt : 0)
          .toString(QStringLiteral("yyyy-MM-dd HH:mm"));
  QStringList lines;
  lines << QStringLiteral("제목: ") + r.subject;
  lines << QStringLiteral("보낸사람: %1 <%2>").arg(r.fromName, r.fromAddr);
  lines << QStringLiteral("받는사람: ") + r.toAddrs;
  lines << QStringLiteral("날짜: ") + date;
  lines << QStringLiteral("폴더: ") + r.folder;
  if (!attachNames.isEmpty()) {
    lines << QStringLiteral("첨부: ") + attachNames.join(QStringLiteral(", "));
  }
  lines << QStringLiteral("본문:") << excerptForAi(detail);
  return lines.join(QLatin1Char('\n'));
}

QString searchSystem() {
  return QStringLiteral(
      "당신은 메일 검색 질의를 구조화하는 비서입니다. 반드시 JSON 객체 하나만 "
      "출력하세요(코드펜스 금지):\n"
      "{\"keywords\":[\"검색어\"],\"from\":\"보낸사람\",\"after\":\"YYYY-MM-DD\","
      "\"before\":\"YYYY-MM-DD\"}\n"
      "날짜나 사람 조건이 없으면 빈 문자열, 핵심 키워드 1~4개만 넣습니다.");
}

QString searchUser(const QString& question, qint64 nowMs) {
  const QString today = QDateTime::fromMSecsSinceEpoch(nowMs)
                            .toString(QStringLiteral("yyyy-MM-dd"));
  return QStringLiteral("오늘 날짜: %1\n질문: %2").arg(today, question);
}

QString chatSystem() {
  return QStringLiteral(
      "당신은 사내 로컬 Qwen입니다. Sol Mail의 연결 테스트 대화 상대로, "
      "사용자의 한 줄 질문에 한국어로 두세 문장 이내로 짧게 답하세요.");
}

}  // namespace aiprompts
