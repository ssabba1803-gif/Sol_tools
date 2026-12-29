#pragma once

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QTemporaryDir>

#include "Check.h"
#include "P1GuardCases.h"
#include "agent/AgentGuard.h"
#include "core/CommandPlanner.h"
#include "core/PathMapper.h"

inline void stabilityGuardCases() {
  // --- auto mode: inline code flags, wrappers, sed -i ---
  CHECK(denied({QStringLiteral("python3"), QStringLiteral("-c"),
                QStringLiteral("print(1)")}, true));
  CHECK(denied({QStringLiteral("python"), QStringLiteral("-uc"),
                QStringLiteral("print(1)")}, true));
  CHECK(!denied({QStringLiteral("python3"), QStringLiteral("gen.py")}, true));
  CHECK(denied({QStringLiteral("node"), QStringLiteral("-e"),
                QStringLiteral("1+1")}, true));
  CHECK(denied({QStringLiteral("node"), QStringLiteral("--eval"),
                QStringLiteral("1+1")}, true));
  CHECK(denied({QStringLiteral("perl"), QStringLiteral("-e"),
                QStringLiteral("print 1")}, true));
  CHECK(denied({QStringLiteral("sed"), QStringLiteral("-i"),
                QStringLiteral("s/a/b/"), QStringLiteral("f")}, true));
  CHECK(denied({QStringLiteral("sed"), QStringLiteral("-ni"),
                QStringLiteral("1p"), QStringLiteral("f")}, true));
  CHECK(!denied({QStringLiteral("sed"), QStringLiteral("s/a/b/"),
                 QStringLiteral("f")}, true));
  CHECK(denied({QStringLiteral("env"), QStringLiteral("FOO=1"),
                QStringLiteral("bash"), QStringLiteral("-c"),
                QStringLiteral("echo hi")}, true));
  CHECK(denied({QStringLiteral("timeout"), QStringLiteral("5"),
                QStringLiteral("sh"), QStringLiteral("-c"),
                QStringLiteral("echo hi")}, true));
  CHECK(denied({QStringLiteral("busybox"), QStringLiteral("sh"),
                QStringLiteral("-c"), QStringLiteral("echo hi")}, true));
  CHECK(denied({QStringLiteral("cscript"), QStringLiteral("x.vbs")}, true));
  CHECK(denied({QStringLiteral("env"), QStringLiteral("FOO=1"),
                QStringLiteral("rm"), QStringLiteral("-rf"),
                QStringLiteral("x")}, false));
  // --- destructive commands blocked in every mode ---
  CHECK(denied({QStringLiteral("find"), QStringLiteral("."),
                QStringLiteral("-name"), QStringLiteral("*.tmp"),
                QStringLiteral("-delete")}));
  CHECK(denied({QStringLiteral("git"), QStringLiteral("clean"),
                QStringLiteral("-fdx")}));
  CHECK(denied({QStringLiteral("git"), QStringLiteral("-C"),
                QStringLiteral("repo"), QStringLiteral("clean"),
                QStringLiteral("-fd")}));
  CHECK(denied({QStringLiteral("xargs"), QStringLiteral("rm")}));
  CHECK(denied({QStringLiteral("xargs"), QStringLiteral("-0"),
                QStringLiteral("rm")}));
  CHECK(denied({QStringLiteral("rm"), QStringLiteral("-r"),
                QStringLiteral("/home/sol")}));
  CHECK(denied({QStringLiteral("sh"), QStringLiteral("-c"),
                QStringLiteral("find . -delete")}));
  CHECK(denied({QStringLiteral("cmd"), QStringLiteral("/c"),
                QStringLiteral("rd /s/q C:\\build")}));
  CHECK(denied({QStringLiteral("sh"), QStringLiteral("-c"),
                QStringLiteral("git clean -fdx")}));
  CHECK(denied({QStringLiteral("sh"), QStringLiteral("-c"),
                QStringLiteral("ls | xargs rm")}));
  CHECK(!denied({QStringLiteral("git"), QStringLiteral("status")}));
  CHECK(!denied({QStringLiteral("find"), QStringLiteral("."),
                 QStringLiteral("-name"), QStringLiteral("*.c")}));

  // --- describeArgv quoting/escaping + runArgvFromArgs precedence ---
  const QStringList tricky{QStringLiteral("echo"),
                           QStringLiteral("a\"b\\c"),
                           QStringLiteral("plain"),
                           QStringLiteral("two words")};
  const QString shown = guard::describeArgv(tricky);
  CHECK(shown.contains(QStringLiteral("\"a\\\"b\\\\c\"")));
  CHECK(shown.contains(QStringLiteral(" plain ")));
  CHECK(shown.endsWith(QStringLiteral("\"two words\"")));
  const QJsonObject byProgram{{"program", "printf"}, {"args", QJsonArray{"%s"}},
                              {"command", "echo ignored"}};
  CHECK(guard::runArgvFromArgs(byProgram) ==
        QStringList({QStringLiteral("printf"), QStringLiteral("%s")}));
  const QJsonObject byCommand{{"command", "echo hi there"}};
  CHECK(guard::runArgvFromArgs(byCommand) ==
        QStringList({QStringLiteral("echo"), QStringLiteral("hi"),
                     QStringLiteral("there")}));
  const QJsonObject emptyArgs{{"program", "  "}, {"command", ""}};
  CHECK(guard::runArgvFromArgs(emptyArgs).isEmpty());

  // --- PathMapper / CommandPlanner traversal + sshHost validation ---
  CHECK(paths::hasParentTraversal(QStringLiteral("Z:\\a\\..\\..\\etc")));
  CHECK(!paths::hasParentTraversal(QStringLiteral("Z:\\a\\b.c")));
  CHECK(paths::mapToLinux(QStringLiteral("Z:\\work\\..\\..\\etc"),
                          QStringLiteral("Z:\\ -> /home/sol/work/")).isEmpty());
  CHECK(paths::mapToLinux(QStringLiteral("Z:\\work\\sim"),
                          QStringLiteral("Z:\\work\\ -> /home/sol/work/")) ==
        QStringLiteral("/home/sol/work/sim"));
  CHECK(paths::validSshHost(QStringLiteral("sol@10.0.0.5")));
  CHECK(paths::validSshHost(QStringLiteral("build-host")));
  CHECK(!paths::validSshHost(QStringLiteral("-oProxyCommand=sh")));
  CHECK(!paths::validSshHost(QStringLiteral("sol@-bad")));
  CHECK(!paths::validSshHost(QStringLiteral("sol@host x")));
  CHECK(!paths::validSshHost(QStringLiteral("@host")));
  const CommandPlan badHost = cmd::planMake(
      QStringLiteral("/tmp"), QStringLiteral("make"),
      QStringLiteral("-oProxyCommand=x"), QStringLiteral("Z:\\ -> /w/"));
  CHECK(!badHost.valid);
  const CommandPlan badPath = cmd::planMake(
      QStringLiteral("/tmp/../etc"), QStringLiteral("make"), QString(),
      QString());
  CHECK(!badPath.valid);
}
