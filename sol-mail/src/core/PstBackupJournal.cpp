#include "core/PstBackupJournal.h"

#include <QFile>
#include <QSaveFile>
#include <QTextStream>

namespace pstbackup::journal {

namespace {

QString cleanField(const QString& s) {
  QString out = s;
  out.remove(QLatin1Char('\t'));
  out.remove(QLatin1Char('\n'));
  out.remove(QLatin1Char('\r'));
  return out;
}

}  // namespace

QString pathFor(const QString& pstPath) {
  return pstPath + QStringLiteral(".solmail-index");
}

Journal load(const QString& path) {
  Journal jr;
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
    return jr;
  }
  while (!f.atEnd()) {
    const QString line = QString::fromUtf8(f.readLine()).trimmed();
    if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
      continue;
    }
    const QString key = line.section(QLatin1Char('\t'), 0, 0);
    if (key.isEmpty()) {
      continue;
    }
    jr.keys.insert(key);
    jr.lines.append(line);
  }
  return jr;
}

bool save(const QString& path, const QStringList& lines) {
  QSaveFile f(path);
  if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
    return false;
  }
  QTextStream ts(&f);
  ts.setEncoding(QStringConverter::Utf8);
  for (const QString& line : lines) {
    ts << line << '\n';
  }
  ts.flush();
  return f.commit();
}

QString lineFor(const MailRef& m) {
  return QStringLiteral("%1\t%2\t%3\t%4")
      .arg(mailKey(m), cleanField(m.entryId), cleanField(m.messageId))
      .arg(m.receivedMs);
}

}  // namespace pstbackup::journal
