#include <QCoreApplication>

#include "Check.h"

int runImapParseChecks();
int runImapParseExtraChecks();
int runImapUtilChecks();
int runImapJournalChecks();
int runImapClientChecks();
int runImapSourceChecks();
int runImapRestoreChecks();
int runImapRoundTripChecks();

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  runImapParseChecks();
  runImapParseExtraChecks();
  runImapUtilChecks();
  runImapJournalChecks();
  runImapClientChecks();
  runImapSourceChecks();
  runImapRestoreChecks();
  runImapRoundTripChecks();
  return finishTest("sol_imap_tests");
}
