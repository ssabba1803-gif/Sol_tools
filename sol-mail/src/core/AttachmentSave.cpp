#include "core/AttachmentSave.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#include "core/AttachmentPolicy.h"
#include "core/AttachmentVisibility.h"
#include "core/TextUtil.h"

namespace attachsave {
namespace {

bool writeUncompressed(const QString& src, const QString& dest) {
  QFile f(src);
  if (!f.open(QIODevice::ReadOnly)) {
    return false;
  }
  const QByteArray raw = f.readAll();
  const QByteArray out = qUncompress(raw);
  if (out.isEmpty() && !raw.isEmpty()) {
    return false;
  }
  QSaveFile o(dest);
  if (!o.open(QIODevice::WriteOnly)) {
    return false;
  }
  o.write(out);
  return o.commit();
}

void splitName(const QString& safe, QString* base, QString* ext) {
  const int dot = safe.lastIndexOf(QLatin1Char('.'));
  if (dot <= 0) {
    *base = safe;
    ext->clear();
    return;
  }
  *base = safe.left(dot);
  *ext = safe.mid(dot);
}

}  // namespace

QString uniqueFilePath(const QString& dir, const QString& name) {
  const QString safe = textutil::sanitizeFileName(name);
  const QDir d(dir);
  QString base;
  QString ext;
  splitName(safe, &base, &ext);
  QString candidate = d.filePath(safe);
  for (int i = 1; i < 10000 && QFileInfo::exists(candidate); ++i) {
    candidate = d.filePath(
        QStringLiteral("%1 (%2)%3").arg(base).arg(i).arg(ext));
  }
  return candidate;
}

SaveResult saveAll(const QVector<AttachmentRow>& rows, const QString& root,
                   const QString& destDir, const QString& bodyHtml) {
  SaveResult r;
  if (destDir.trimmed().isEmpty()) {
    r.error = QStringLiteral("저장 폴더가 없습니다.");
    return r;
  }
  if (!QDir().mkpath(destDir)) {
    r.error = QStringLiteral("저장 폴더를 만들지 못했습니다.");
    return r;
  }
  for (const AttachmentRow& a : rows) {
    if (!attachvis::isVisibleRow(a, bodyHtml)) {
      continue;
    }
    const QString src = QDir(root).filePath(a.relPath);
    if (a.relPath.isEmpty() || !QFileInfo::exists(src)) {
      ++r.failed;
      continue;
    }
    const QString dest = uniqueFilePath(destDir, a.name);
    const bool ok = a.compressed ? writeUncompressed(src, dest)
                                 : QFile::copy(src, dest);
    if (!ok) {
      ++r.failed;
      continue;
    }
    writeZoneIdentifier(dest);
    ++r.saved;
    r.files.append(dest);
  }
  if (r.saved == 0 && r.failed > 0) {
    r.error = QStringLiteral("첨부 파일을 저장하지 못했습니다.");
  }
  return r;
}

}  // namespace attachsave
