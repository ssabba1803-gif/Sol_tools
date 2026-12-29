#include "Check.h"
#include "RedTeamSession.h"
#include "RedTeamSse.h"

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  hostileSse();
  clientHostile();
  sessionQueueAbort();
  storeFailureNotice();
  return finishTest("qwen_redteam_tests");
}
