#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QPushButton>
#include <QTemporaryDir>

#include "Check.h"
#include "StoreFixture.h"
#include "core/AttachmentSave.h"
#include "ui/AttachmentPanel.h"

namespace savefix {

bool writeRaw(const QString& path, const QByteArray& data) {
  QDir().mkpath(QFileInfo(path).absolutePath());
  QFile f(path);
  if (!f.open(QIODevice::WriteOnly)) {
    return false;
  }
  return f.write(data) == data.size();
}

QByteArray readAll(const QString& path) {
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) {
    return {};
  }
  return f.readAll();
}

QVector<AttachmentRow> sampleRows(const QString& root) {
  QVector<AttachmentRow> rows;
  AttachmentRow a;
  a.name = QStringLiteral("report.txt");
  a.mime = QStringLiteral("text/plain");
  a.relPath = QStringLiteral("2026/12/doc.txt");
  a.sizeBytes = 5;
  rows.append(a);
  AttachmentRow b = a;
  b.name = QStringLiteral("report.txt");  // duplicate name -> "report (1).txt"
  rows.append(b);
  AttachmentRow c;
  c.name = QStringLiteral("sig.png");
  c.mime = QStringLiteral("image/png");
  c.contentId = QStringLiteral("cid1");
  c.isInline = true;
  c.relPath = QStringLiteral("2026/12/doc.txt");
  rows.append(c);
  AttachmentRow d;
  d.name = QStringLiteral("big.log");
  d.mime = QStringLiteral("text/plain");
  d.relPath = QStringLiteral("2026/12/big.log.gz");
  d.compressed = true;
  rows.append(d);
  Q_UNUSED(root);
  return rows;
}

void uniqueNameCases(const QString& dir) {
  CHECK(QFileInfo(attachsave::uniqueFilePath(dir, "a.txt")).fileName() ==
        QStringLiteral("a.txt"));
  CHECK(writeRaw(dir + "/a.txt", "1"));
  CHECK(QFileInfo(attachsave::uniqueFilePath(dir, "a.txt")).fileName() ==
        QStringLiteral("a (1).txt"));
  CHECK(writeRaw(dir + "/a (1).txt", "2"));
  CHECK(QFileInfo(attachsave::uniqueFilePath(dir, "a.txt")).fileName() ==
        QStringLiteral("a (2).txt"));
  CHECK(QFileInfo(attachsave::uniqueFilePath(dir, "noext")).fileName() ==
        QStringLiteral("noext"));
  CHECK(writeRaw(dir + "/noext", "x"));
  CHECK(QFileInfo(attachsave::uniqueFilePath(dir, "noext")).fileName() ==
        QStringLiteral("noext (1)"));
}

void saveAllCases(const QString& base) {
  const QString root = base + "/root";
  const QString dest = base + "/downloads";
  CHECK(writeRaw(root + "/2026/12/doc.txt", "hello"));
  CHECK(writeRaw(root + "/2026/12/big.log.gz",
                 qCompress(QByteArray("big log line\nline2\n"), 6)));
  const QVector<AttachmentRow> rows = sampleRows(root);
  const QString body = QStringLiteral("<img src=\"cid:cid1\">");
  const attachsave::SaveResult r1 = attachsave::saveAll(rows, root, dest, body);
  CHECK(r1.saved == 3 && r1.failed == 0);
  CHECK(r1.error.isEmpty());
  CHECK(readAll(dest + "/report.txt") == "hello");
  CHECK(readAll(dest + "/report (1).txt") == "hello");
  CHECK(readAll(dest + "/big.log") == "big log line\nline2\n");
  CHECK(!QFileInfo::exists(dest + "/sig.png"));  // inline cid: excluded
  // Second save never overwrites: numbers keep climbing.
  const attachsave::SaveResult r2 = attachsave::saveAll(rows, root, dest, body);
  CHECK(r2.saved == 3 && r2.failed == 0);
  CHECK(readAll(dest + "/report (2).txt") == "hello");
  CHECK(readAll(dest + "/report (3).txt") == "hello");
  CHECK(readAll(dest + "/big (1).log") == "big log line\nline2\n");
  // A path-traversal name stays inside the destination folder.
  AttachmentRow evil;
  evil.name = QStringLiteral("..\\..\\evil.txt");
  evil.mime = QStringLiteral("text/plain");
  evil.relPath = QStringLiteral("2026/12/doc.txt");
  const attachsave::SaveResult r3 =
      attachsave::saveAll({evil}, root, dest, QString());
  CHECK(r3.saved == 1);
  CHECK(QFileInfo(r3.files.first()).absolutePath() ==
        QDir(dest).absolutePath());
  // Missing source counts as failed, not saved.
  AttachmentRow gone;
  gone.name = QStringLiteral("gone.pdf");
  gone.relPath = QStringLiteral("2026/12/gone.pdf");
  const attachsave::SaveResult r4 =
      attachsave::saveAll({gone}, root, dest, QString());
  CHECK(r4.saved == 0 && r4.failed == 1 && !r4.error.isEmpty());
  const attachsave::SaveResult r5 =
      attachsave::saveAll(rows, root, QString(), body);
  CHECK(r5.saved == 0 && !r5.error.isEmpty());
}

}  // namespace savefix
