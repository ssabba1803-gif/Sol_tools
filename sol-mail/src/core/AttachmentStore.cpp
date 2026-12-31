#include "core/AttachmentStore.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#include "core/Sha256.h"
#include "core/TextUtil.h"

AttachmentStore::AttachmentStore(const QString& root) : m_root(root) {}

QString AttachmentStore::absolutePath(const QString& relPath) const {
  return QDir(m_root).filePath(relPath);
}

StoredAttachment AttachmentStore::store(const QByteArray& data,
                                        const QString& name,
                                        qint64 sentAtMs) {
  StoredAttachment r;
  r.sha256 = sha256util::sha256Hex(data);
  r.sizeBytes = data.size();
  const qint64 when =
      sentAtMs > 0 ? sentAtMs : QDateTime::currentMSecsSinceEpoch();
  const QString ym =
      QDateTime::fromMSecsSinceEpoch(when).toString(QStringLiteral("yyyy/MM"));
  const QString dir = QDir(m_root).filePath(ym);
  QDir().mkpath(dir);
  const QString prefix = r.sha256.left(16) + QLatin1Char('_');
  QDir d(dir);
  const QStringList existing =
      d.entryList(QStringList{prefix + QLatin1Char('*')}, QDir::Files);
  for (const QString& name : existing) {
    const QString path = d.filePath(name);
    // 0바이트 캐시 파일(중단·손상 잔재)은 지우고 새로 쓴다.
    if (QFileInfo(path).size() > 0) {
      r.relPath = ym + QLatin1Char('/') + name;
      r.reused = true;
      return r;
    }
    QFile::remove(path);
  }
  const QString safe = textutil::sanitizeFileName(name);
  const QString fileName = prefix + safe;
  QSaveFile f(d.filePath(fileName));
  if (!f.open(QIODevice::WriteOnly)) {
    r.relPath.clear();
    return r;
  }
  f.write(data);
  if (!f.commit()) {
    r.relPath.clear();
    return r;
  }
  r.relPath = ym + QLatin1Char('/') + fileName;
  return r;
}

bool AttachmentStore::compress(const QString& relPath, QString* newRel,
                               qint64* newSize, bool removeSource) {
  if (relPath.isEmpty() || relPath.endsWith(QStringLiteral(".gz"))) {
    return false;
  }
  const QString abs = absolutePath(relPath);
  QFile in(abs);
  if (!in.open(QIODevice::ReadOnly)) {
    return false;
  }
  const QByteArray raw = in.readAll();
  in.close();
  const QByteArray packed = qCompress(raw, 6);
  if (packed.isEmpty() || packed.size() >= raw.size()) {
    return false;
  }
  const QString newRelPath = relPath + QStringLiteral(".gz");
  QSaveFile out(absolutePath(newRelPath));
  if (!out.open(QIODevice::WriteOnly)) {
    return false;
  }
  out.write(packed);
  if (!out.commit()) {
    return false;
  }
  if (removeSource) {
    QFile::remove(abs);
  }
  if (newRel) {
    *newRel = newRelPath;
  }
  if (newSize) {
    *newSize = packed.size();
  }
  return true;
}

bool AttachmentStore::removeFile(const QString& relPath) {
  if (relPath.isEmpty()) {
    return false;
  }
  return QFile::remove(absolutePath(relPath));
}
