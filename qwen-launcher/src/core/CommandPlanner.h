#pragma once

#include <QString>
#include <QStringList>

struct CommandPlan {
  bool isMake = false;
  bool valid = false;
  QString workDir;    // local working directory (empty for ssh runs)
  QString remoteDir;  // mapped Linux directory for ssh runs
  QString target;
  QString program;  // "make" or "ssh"
  QStringList args;
  QString display;  // human-readable command shown on the card
  QString error;
};

namespace cmd {

bool isMakeRequest(const QString& text);
QString extractTarget(const QString& text);
CommandPlan planMake(const QString& path, const QString& text,
                     const QString& sshHost, const QString& pathMap);

}  // namespace cmd
