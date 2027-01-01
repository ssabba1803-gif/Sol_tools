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
int runImapRetryChecks();
int runImapFolderChecks();
int runImapRestoreDupChecks();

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
  runImapRetryChecks();
  runImapFolderChecks();
  runImapRestoreDupChecks();
  return finishTest("sol_imap_tests");
}
