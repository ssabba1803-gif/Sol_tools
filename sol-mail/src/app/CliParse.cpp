#include <iostream>

#include <QStringList>

#ifdef Q_OS_WIN
#include <windows.h>
#include <shellapi.h>
#endif

#include "app/CliRunner.h"

namespace {

QStringList rawArgs(int argc, char** argv) {
#ifdef Q_OS_WIN
  int n = 0;
  LPWSTR* wide = CommandLineToArgvW(GetCommandLineW(), &n);
  if (wide != nullptr) {
    QStringList out;
    for (int i = 0; i < n; ++i) {
      out.append(QString::fromWCharArray(wide[i]));
    }
    LocalFree(wide);
    return out;
  }
#endif
  QStringList out;
  for (int i = 0; i < argc; ++i) {
    out.append(QString::fromLocal8Bit(argv[i]));
  }
  return out;
}

}  // namespace

CliOptions parseCli(int argc, char** argv) {
  const QStringList args = rawArgs(argc, argv);
  CliOptions c;
  for (int i = 1; i < args.size(); ++i) {
    const QString a = args.at(i);
    auto next = [&]() {
      return i + 1 < args.size() ? args.at(++i) : QString();
    };
    if (a == QStringLiteral("--version")) {
      c.version = true;
    } else if (a == QStringLiteral("--help") || a == QStringLiteral("-h")) {
      c.help = true;
    } else if (a == QStringLiteral("--self-test")) {
      c.selfTest = true;
    } else if (a == QStringLiteral("--backup-now")) {
      c.backupNow = true;
    } else if (a == QStringLiteral("--weekly-cleanup-scan")) {
      c.weeklyScan = true;
    } else if (a == QStringLiteral("--print-schedule")) {
      c.printSchedule = true;
    } else if (a == QStringLiteral("--apply-command")) {
      c.hasCommand = true;
      c.command = next();
    } else if (a == QStringLiteral("--data-dir")) {
      c.dataDir = next();
    } else if (a == QStringLiteral("--eml-dir")) {
      c.emlDir = next();
    } else if (a == QStringLiteral("--backup-dir")) {
      c.backupDir = next();
    }
  }
  return c;
}

bool isHeadless(const CliOptions& c) {
  return c.backupNow || c.weeklyScan || c.printSchedule || c.hasCommand ||
         c.selfTest;
}

void printHelp() {
  std::cout
      << "Sol Mail 1.3.0 — lightweight local AI mail assistant\n"
         "Usage: sol-mail [options]\n"
         "  --version                  print version\n"
         "  --self-test                run built-in self test\n"
         "  --backup-now               headless incremental backup (midnight "
         "task)\n"
         "  --weekly-cleanup-scan      scan cleanup candidates only (no "
         "deletion)\n"
         "  --apply-command \"TEXT\"     change schedule by assistant phrase\n"
         "  --print-schedule           print schtasks commands + next run\n"
         "  --data-dir DIR             override data folder\n"
         "  --eml-dir DIR              override .eml folder (backup-now)\n"
         "  --backup-dir DIR           override backup folder\n";
}
