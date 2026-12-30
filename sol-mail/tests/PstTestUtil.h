#pragma once

#include <QFile>
#include <QString>
#include <QVector>

#include "FakePstPort.h"

namespace pstfix {

inline QString readText(const QString& path) {
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) {
    return QString();
  }
  return QString::fromUtf8(f.readAll());
}

inline int lineCount(const QString& path) {
  return int(readText(path).count(QLatin1Char('\n')));
}

inline QVector<pstbackup::MailRef> sampleInbox() {
  return {makeMail(QStringLiteral("e1"), QStringLiteral("<a@x>"), 1000,
                   QStringLiteral("A"), 1000),
          makeMail(QStringLiteral("e2"), QStringLiteral("<b@x>"), 2000,
                   QStringLiteral("B"), 2000),
          makeMail(QStringLiteral("e3"), QString(), 3000,
                   QStringLiteral("내부메일"), 3000)};
}

inline QVector<pstbackup::MailRef> sampleSent() {
  return {makeMail(QStringLiteral("e4"), QStringLiteral("<d@x>"), 4000,
                   QStringLiteral("D"), 1000),
          makeMail(QStringLiteral("e5"), QStringLiteral("<e@x>"), 5000,
                   QStringLiteral("E"), 1000)};
}

inline qint64 bigFree(const QString&) { return qint64(1) << 30; }

}  // namespace pstfix
