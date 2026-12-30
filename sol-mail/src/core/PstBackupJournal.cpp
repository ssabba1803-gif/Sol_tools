#include "core/PstBackupJournal.h"

#include <QFile>
#include <QSaveFile>

namespace pstbackup::journal {

namespace {

QString cleanField(const QString& s) {
  QString out = s;
  out.remove(QLatin1Char('\t'));
  out.remove(QLatin1Char('\n'));
  out.remove(QLatin1Char('\r'));
  out.remove(QChar(0));
  return out;
}

bool validKey(const QString& key) {
  if (key.size() < 3) {
    return false;
  }
  return key.startsWith(QLatin1String("m:")) ||
         key.startsWith(QLatin1String("e:"));
}

}  // namespace

QString pathFor(const QString& pstPath) {
  return pstPath + QStringLiteral(".solmail-index");
}

Journal load(const QString& path) {
  Journal jr;
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) {
    return jr;
  }
  QByteArray data = f.readAll();
  if (data.startsWith("\xEF\xBB\xBF")) {
    data.remove(0, 3);
  }
  const QList<QByteArray> rows = data.split('\n');
  for (const QByteArray& row : rows) {
    const QString line = QString::fromUtf8(row).trimmed();
    if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
      continue;
    }
    if (line.contains(QChar(0))) {
      continue;
    }
    const QString key = line.section(QLatin1Char('\t'), 0, 0);
    if (!validKey(key) || jr.keys.contains(key)) {
      continue;
    }
    jr.keys.insert(key);
    jr.lines.append(line);
  }
  return jr;
}

bool save(const QString& path, const QStringList& lines) {
  if (path.trimmed().isEmpty()) {
    return false;
  }
  QSaveFile f(path);
  if (!f.open(QIODevice::WriteOnly)) {
    return false;
  }
  QByteArray bytes;
  for (const QString& line : lines) {
    bytes += line.toUtf8();
    bytes += '\n';
  }
  if (f.write(bytes) != bytes.size()) {
    f.cancelWriting();
    return false;
  }
  return f.commit();
}

QString lineFor(const MailRef& m) {
  return QStringLiteral("%1\t%2\t%3\t%4")
      .arg(cleanField(mailKey(m)), cleanField(m.entryId),
           cleanField(m.messageId))
      .arg(m.receivedMs);
}

}  // namespace pstbackup::journal
