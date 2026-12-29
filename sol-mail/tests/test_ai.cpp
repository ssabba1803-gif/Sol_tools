#include <QCoreApplication>

#include "Check.h"
#include "core/AiClassifyParser.h"
#include "core/UrlPolicy.h"

int runAiClientTests();
int runAiQueueTests();
int runAiRedirectTests();

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);

  const Classification fenced = aiparse::parseClassification(QStringLiteral(
      "```json\n{\"priority\":\"now\",\"summary\":\"파형 확인 후 회신\","
      "\"project\":\"FPGA\"}\n```"));
  CHECK(fenced.valid && fenced.priority == Priority::Now);
  CHECK(fenced.summary == QStringLiteral("파형 확인 후 회신"));
  CHECK(fenced.projectTag == QStringLiteral("FPGA"));
  const Classification waiting = aiparse::parseClassification(QStringLiteral(
      "{\"priority\":\"waiting\",\"summary\":\"회의 자료 검토\","
      "\"project\":\"\"}"));
  CHECK(waiting.valid && waiting.priority == Priority::Waiting);
  const Classification kr = aiparse::parseClassification(
      QStringLiteral("{\"priority\":\"지금\",\"summary\":\"x\"}"));
  CHECK(kr.valid && kr.priority == Priority::Now);
  const Classification info = aiparse::parseClassification(
      QStringLiteral("{\"priority\":\"info\",\"summary\":\"공지\"}"));
  CHECK(info.valid && info.priority == Priority::Info);
  const Classification bad =
      aiparse::parseClassification(QStringLiteral("not a json answer"));
  CHECK(!bad.valid && bad.priority == Priority::Unknown);
  CHECK(aiparse::extractJsonObject(
            QStringLiteral("x {\"a\":\"}\",\"b\":{\"c\":1}} y")) ==
        QStringLiteral("{\"a\":\"}\",\"b\":{\"c\":1}}"));
  const AiSearchIntent si = aiparse::parseSearchIntent(QStringLiteral(
      "{\"keywords\":[\"FPGA\",\"타이밍\"],\"from\":\"김과장\","
      "\"after\":\"2026-12-01\",\"before\":\"\"}"));
  CHECK(si.valid && si.keywords.size() == 2 &&
        si.from == QStringLiteral("김과장") &&
        si.after == QStringLiteral("2026-12-01"));
  CHECK(!aiparse::parseSearchIntent(QStringLiteral("nope")).valid);

  // URL policy: local-only by default, exact host parsing (no prefix match).
  CHECK(urlpolicy::isLocalUrl(QStringLiteral("http://127.0.0.1:8000/v1")));
  CHECK(urlpolicy::isLocalUrl(QStringLiteral("http://localhost:8000/v1")));
  CHECK(!urlpolicy::isLocalUrl(QStringLiteral("http://127.0.0.1.evil.com/v1")));
  CHECK(!urlpolicy::isLocalUrl(QStringLiteral("http://127.0.0.1@evil.com/v1")));
  CHECK(urlpolicy::chatCompletionsUrl(
            QStringLiteral("http://127.0.0.1:8000/v1")) ==
        QStringLiteral("http://127.0.0.1:8000/v1/chat/completions"));
  CHECK(!urlpolicy::checkBaseUrl(QStringLiteral("http://10.1.2.3:8000/v1"))
             .isEmpty());
  CHECK(urlpolicy::checkBaseUrl(QStringLiteral("http://127.0.0.1:8000/v1"))
            .isEmpty());

  runAiClientTests();
  runAiQueueTests();
  runAiRedirectTests();
  return finishTest("sol_ai_tests");
}
