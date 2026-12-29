#pragma once

#include <QString>

struct CliOptions {
  bool version = false;
  bool help = false;
  bool selfTest = false;
  bool backupNow = false;
  bool weeklyScan = false;
  bool printSchedule = false;
  bool hasCommand = false;
  QString command;
  QString dataDir;
  QString emlDir;
  QString backupDir;
};

CliOptions parseCli(int argc, char** argv);
void printHelp();
bool isHeadless(const CliOptions& c);
int runHeadless(const CliOptions& c);
int runSelfTest();
