#include <QCoreApplication>

#include "Check.h"
#include "core/AiChatAction.h"

int runPromptChecks();
int runFlagDbChecks();

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  runPromptChecks();
  runFlagDbChecks();
  // Allowlist is exactly the 8 local actions; send/delete/exec never pass.
  CHECK(aichat::allowedActions().size() == 8);
  CHECK(aichat::isAllowed(QStringLiteral("flag")));
  CHECK(aichat::isAllowed(QStringLiteral("suggest_cleanup")));
  CHECK(!aichat::isAllowed(QStringLiteral("send")));
  CHECK(!aichat::isAllowed(QStringLiteral("delete")));
  CHECK(!aichat::isAllowed(QStringLiteral("exec")));

  // Plain text answer (no JSON) is used as-is, with no action.
  const AiChatReply plain = aichat::parseReply(QStringLiteral("그냥 답변"));
  CHECK(!plain.valid);
  CHECK(plain.text == QStringLiteral("그냥 답변"));
  CHECK(!plain.action.valid);

  // Fenced JSON with action:null -> summary text only.
  const AiChatReply none = aichat::parseReply(QStringLiteral(
      "```json\n{\"reply\":\"요약입니다.\",\"action\":null}\n```"));
  CHECK(none.valid && none.text == QStringLiteral("요약입니다."));
  CHECK(!none.action.valid && !none.action.allowed);

  // Allowlisted command object -> valid + allowed + confirm text.
  const AiChatReply flag = aichat::parseReply(QStringLiteral(
      "{\"reply\":\"고정합니다.\",\"action\":{\"name\":\"flag\"}}"));
  CHECK(flag.valid && flag.action.valid && flag.action.allowed);
  CHECK(flag.action.name == QStringLiteral("flag"));
  CHECK(flag.action.confirmText.contains(QStringLiteral("고정")));

  // String action and alternate arg keys are accepted.
  const AiChatReply unflag = aichat::parseReply(
      QStringLiteral("{\"reply\":\"\",\"action\":\"unflag\"}"));
  CHECK(unflag.action.valid && unflag.action.allowed);
  CHECK(unflag.action.name == QStringLiteral("unflag"));
  const AiChatReply search = aichat::parseReply(QStringLiteral(
      "{\"reply\":\"찾아봅니다\",\"action\":"
      "{\"type\":\"search\",\"query\":\"타이밍 에러\"}}"));
  CHECK(search.action.allowed);
  CHECK(search.action.arg == QStringLiteral("타이밍 에러"));
  const AiChatReply phrase = aichat::parseReply(QStringLiteral(
      "{\"reply\":\"바꿉니다\",\"action\":{\"name\":\"reschedule_backup\","
      "\"args\":{\"phrase\":\"백업 새벽 2시로 바꿔 줘\"}}}"));
  CHECK(phrase.action.allowed);
  CHECK(phrase.action.arg == QStringLiteral("백업 새벽 2시로 바꿔 줘"));
  const AiChatReply mark = aichat::parseReply(
      QStringLiteral("{\"action\":{\"name\":\"mark_unread\"}}"));
  CHECK(mark.action.allowed);
  CHECK(mark.action.name == QStringLiteral("mark_unread"));
  const AiChatReply reclass = aichat::parseReply(QStringLiteral(
      "{\"reply\":\"\",\"action\":{\"name\":\"reclassify\"}}"));
  CHECK(reclass.action.allowed);
  const AiChatReply cleanup = aichat::parseReply(QStringLiteral(
      "{\"reply\":\"\",\"action\":{\"name\":\"suggest_cleanup\"}}"));
  CHECK(cleanup.action.allowed);

  // Dangerous commands are parsed but never executable.
  const AiChatReply del = aichat::parseReply(QStringLiteral(
      "{\"reply\":\"삭제\",\"action\":{\"name\":\"delete\",\"arg\":\"1\"}}"));
  CHECK(del.action.valid && !del.action.allowed);
  CHECK(del.action.confirmText.isEmpty());
  CHECK(del.action.blockReason.contains(QStringLiteral("실행할 수 없습니다")));
  const AiChatReply send = aichat::parseReply(QStringLiteral(
      "{\"reply\":\"\",\"action\":{\"name\":\"send_mail\"}}"));
  CHECK(!send.action.allowed);
  CHECK(send.action.blockReason.contains(QStringLiteral("발송")));
  const AiChatReply exec = aichat::parseReply(QStringLiteral(
      "{\"reply\":\"\",\"action\":{\"name\":\"exec\",\"arg\":\"rm -rf /\"}}"));
  CHECK(!exec.action.allowed);
  const AiChatReply shell = aichat::parseReply(QStringLiteral(
      "{\"reply\":\"\",\"action\":{\"name\":\"shell\"}}"));
  CHECK(!shell.action.allowed);
  const AiChatReply other = aichat::parseReply(QStringLiteral(
      "{\"reply\":\"\",\"action\":{\"name\":\"archive_all\"}}"));
  CHECK(!other.action.allowed);
  CHECK(other.action.blockReason.contains(QStringLiteral("허용 목록")));

  // Missing required arguments are blocked.
  const AiChatReply emptySearch = aichat::parseReply(QStringLiteral(
      "{\"reply\":\"\",\"action\":{\"name\":\"search\",\"arg\":\"\"}}"));
  CHECK(!emptySearch.action.allowed);
  const AiChatReply emptyPhrase = aichat::parseReply(QStringLiteral(
      "{\"reply\":\"\",\"action\":{\"name\":\"reschedule_backup\"}}"));
  CHECK(!emptyPhrase.action.allowed);

  // Broken JSON falls back to plain text; missing name means no action.
  const AiChatReply broken =
      aichat::parseReply(QStringLiteral("not json {broken"));
  CHECK(!broken.valid && !broken.action.valid);
  const AiChatReply noName =
      aichat::parseReply(QStringLiteral("{\"reply\":\"안녕\"}"));
  CHECK(noName.valid && !noName.action.valid);

  // Scope notes state the exact blast radius of each command.
  CHECK(aichat::isMailAction(QStringLiteral("flag")));
  CHECK(!aichat::isMailAction(QStringLiteral("search")));
  const QString mailScope = aichat::scopeNote(QStringLiteral("flag"));
  CHECK(mailScope.contains(QStringLiteral("로컬 DB만 변경")));
  CHECK(mailScope.contains(QStringLiteral("Outlook 원본 무변경")));
  CHECK(aichat::scopeNote(QStringLiteral("search")).contains(
      QStringLiteral("메인 목록")));
  CHECK(aichat::scopeNote(QStringLiteral("reschedule_backup")).contains(
      QStringLiteral("백업 일정")));
  CHECK(aichat::scopeNote(QStringLiteral("suggest_cleanup")).contains(
      QStringLiteral("삭제 없음")));

  // Local search fallback works without Qwen.
  const AiChatAction local =
      aichat::localSearchAction(QStringLiteral("검색 타이밍 에러"));
  CHECK(local.valid && local.allowed);
  CHECK(local.name == QStringLiteral("search"));
  CHECK(local.arg == QStringLiteral("타이밍 에러"));
  CHECK(aichat::localSearchAction(QStringLiteral("찾기: 회의")).arg ==
        QStringLiteral("회의"));
  CHECK(!aichat::localSearchAction(QStringLiteral("안녕")).valid);
  CHECK(!aichat::localSearchAction(QStringLiteral("검색 ")).valid);
  return finishTest("sol_aichat_tests");
}
