#include "Check.h"
#include "RedTeamCases.h"
#include "RedTeamCases2.h"

int main() {
  redTeamRulesAndExtremes();
  redTeamOccludersAndFuzz();
  redTeamPickerAndHotkeys();
  return finishTest("sol_dim_redteam_tests");
}
