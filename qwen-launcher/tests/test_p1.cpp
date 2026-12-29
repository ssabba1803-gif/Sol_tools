#include <QApplication>

#include "Check.h"
#include "P1ClientCases.h"
#include "P1GuardCases.h"
#include "P1SessionCases.h"
#include "P1ShutdownCases.h"
#include "P1StabilityCases.h"
#include "P1StabilityClient.h"
#include "P1StabilityTools.h"
#include "P1ToolsCases.h"

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  guardBypassCases();
  toolsP1Cases();
  clientTimeoutCases();
  sessionDeleteCases();
  uiShutdownCases();
  stabilityGuardCases();
  stabilityToolsCases();
  stabilityClientCases();
  return finishTest("qwen_p1_tests");
}
