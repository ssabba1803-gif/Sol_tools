#pragma once

#include "Check.h"
#include "agent/AgentGuard.h"

inline bool denied(const QStringList& argv, bool autoMode = false,
                   QString* whyOut = nullptr) {
  QString why;
  const bool ok = guard::checkCommand(argv, &why, autoMode);
  if (whyOut) {
    *whyOut = why;
  }
  return !ok;
}

inline void guardBypassCases() {
  QString why;
  // --- rm flag variants and backslash / path prefixes ---
  CHECK(denied({QStringLiteral("rm"), QStringLiteral("-fr"),
                QStringLiteral("build")}, false, &why));
  CHECK(why.contains(QStringLiteral("강제 삭제")));
  CHECK(denied({QStringLiteral("rm"), QStringLiteral("--recursive"),
                QStringLiteral("--force"), QStringLiteral("build")}));
  CHECK(denied({QStringLiteral("rm"), QStringLiteral("-R"),
                QStringLiteral("-f"), QStringLiteral("build")}));
  CHECK(denied({QStringLiteral("\\rm"), QStringLiteral("-rf"),
                QStringLiteral("build")}));
  CHECK(denied({QStringLiteral("/bin/rm"), QStringLiteral("-rf"),
                QStringLiteral("build")}));
  CHECK(!denied({QStringLiteral("rm"), QStringLiteral("-r"),
                 QStringLiteral("build")}));

  // --- patterns hidden inside sh/bash/cmd/powershell -c strings ---
  CHECK(denied({QStringLiteral("sh"), QStringLiteral("-c"),
                QStringLiteral("echo ok && rm -fr build")}));
  CHECK(denied({QStringLiteral("bash"), QStringLiteral("-c"),
                QStringLiteral("rm --recursive --force build")}));
  CHECK(denied({QStringLiteral("cmd"), QStringLiteral("/c"),
                QStringLiteral("rd /s /q C:\\build")}));
  CHECK(denied({QStringLiteral("cmd"), QStringLiteral("/c"),
                QStringLiteral("del /f /s /q C:\\x.txt")}));
  CHECK(denied({QStringLiteral("powershell"), QStringLiteral("-Command"),
                QStringLiteral("Remove-Item -Recurse -Force C:\\x")}));
  CHECK(denied({QStringLiteral("powershell"), QStringLiteral("-Command"),
                QStringLiteral("Remove-Item -Force -Recurse C:\\x")}));
  CHECK(denied({QStringLiteral("python3"), QStringLiteral("-c"),
                QStringLiteral("import shutil; shutil.rmtree('x')")}));
  CHECK(denied({QStringLiteral("powershell"), QStringLiteral("-Command"),
                QStringLiteral("Stop-Process -Name EXCEL")}));
  CHECK(denied({QStringLiteral("Stop-Process"), QStringLiteral("-Name"),
                QStringLiteral("EXCEL")}));
  CHECK(denied({QStringLiteral("taskkill"), QStringLiteral("/PID"),
                QStringLiteral("4321"), QStringLiteral("/F")}));
  CHECK(denied({QStringLiteral("taskkill"), QStringLiteral("/F"),
                QStringLiteral("/IM"), QStringLiteral("EXCEL.EXE")}));
  CHECK(denied({QStringLiteral("bash"), QStringLiteral("-c"),
                QStringLiteral("sudo rm -rf /")}));
  CHECK(denied({QStringLiteral("sh"), QStringLiteral("-c"),
                QStringLiteral("mkfs.ext4 /dev/sda")}));

  // --- autoMode blocks shells/interpreters outright ---
  const QStringList shells = {
      QStringLiteral("sh"), QStringLiteral("bash"), QStringLiteral("cmd"),
      QStringLiteral("powershell"), QStringLiteral("pwsh"),
      QStringLiteral("wscript"), QStringLiteral("mshta")};
  for (const QString& s : shells) {
    QString r;
    CHECK(denied(QStringList{s, QStringLiteral("-c"),
                             QStringLiteral("echo hi")},
                 true, &r));
    CHECK(r.contains(QStringLiteral("자동")));
  }
  CHECK(denied({QStringLiteral("powershell.exe"), QStringLiteral("-c"),
                QStringLiteral("echo hi")}, true));
  CHECK(denied({QStringLiteral("C:\\Windows\\System32\\cmd.exe"),
                QStringLiteral("/c"), QStringLiteral("dir")}, true));
  // Confirm mode still allows harmless shell lines; auto mode allows
  // non-shell programs.
  CHECK(!denied({QStringLiteral("bash"), QStringLiteral("-c"),
                 QStringLiteral("echo hi")}));
  CHECK(!denied({QStringLiteral("echo"), QStringLiteral("step")}, true));
  CHECK(!denied({QStringLiteral("python3"), QStringLiteral("gen.py")},
                true));
  CHECK(!denied({QStringLiteral("ls"), QStringLiteral("-la")}, true));
  CHECK(!denied({QStringLiteral("clang-format"), QStringLiteral("-i"),
                 QStringLiteral("a.cpp")}));

  // --- withinRoot: drive/fs root prefixes keep the trailing slash ---
  CHECK(guard::withinRoot(QStringLiteral("/"), QStringLiteral("/tmp/x")));
  CHECK(guard::withinRoot(QStringLiteral("C:/"), QStringLiteral("C:/x")));
  CHECK(!guard::withinRoot(QStringLiteral("C:/"), QStringLiteral("D:/x")));
  CHECK(guard::withinRoot(QStringLiteral("/tmp/a"), QStringLiteral("/tmp/a")));
  CHECK(!guard::withinRoot(QStringLiteral("/tmp/a"),
                           QStringLiteral("/tmp/ab")));
}
