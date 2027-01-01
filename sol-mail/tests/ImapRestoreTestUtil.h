#pragma once

#include <QByteArray>
#include <QFile>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>

#include "core/ImapConfig.h"

namespace restoretest {

inline ImapConfig cfgFor(quint16 port,
                         const QString& pw = QStringLiteral("app-pass")) {
  ImapConfig c;
  c.host = QStringLiteral("127.0.0.1");
  c.port = port;
  c.account = QStringLiteral("id@naver.com");
  c.password = pw;
  c.timeoutMs = 1500;
  c.allowPlainLoopback = true;
  return c;
}

inline bool writeFile(const QString& path, const QByteArray& bytes) {
  QFile f(path);
  if (!f.open(QIODevice::WriteOnly)) {
    return false;
  }
  return f.write(bytes) == bytes.size();
}

inline bool hasLoneLf(const QByteArray& data) {
  for (int i = 0; i < data.size(); ++i) {
    if (data.at(i) != '\n') {
      continue;
    }
    if (i == 0 || data.at(i - 1) != '\r') {
      return true;
    }
  }
  return false;
}

inline QStringList makeBackupFiles(const QTemporaryDir& tmp) {
  const QString a = tmp.filePath(QStringLiteral("a.eml"));
  const QString b = tmp.filePath(QStringLiteral("b.eml"));
  const QString poison = tmp.filePath(QStringLiteral("poison.eml"));
  writeFile(a, "Subject: A\nMessage-ID: <a@test>\n\nbody a\n");
  writeFile(b, "Subject: B\n\nbody b\n");
  writeFile(poison,
            "Subject: P\nMessage-ID: <p@test>\nX-Poison: POISON\n\np\n");
  return QStringList{a, b, poison};
}

}  // namespace restoretest
