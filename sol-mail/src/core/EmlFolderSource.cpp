#include "core/EmlFolderSource.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>

#include "core/EmlParser.h"
#include "core/ErrorUtil.h"

namespace {
const qint64 kMaxFileBytes = 64 * 1024 * 1024;
}

EmlFolderSource::EmlFolderSource(const QString& folder) : m_folder(folder) {}

QString EmlFolderSource::displayName() const {
  return QStringLiteral(".eml 폴더");
}

bool EmlFolderSource::testConnection(QString* err) {
  m_scanCount = 0;
  const QString dir = m_folder.trimmed();
  if (dir.isEmpty()) {
    setErrText(err, QStringLiteral(".eml 폴더 경로가 비어 있습니다."));
    return false;
  }
  QDir d(dir);
  if (!d.exists()) {
    setErrText(err, QStringLiteral("폴더가 없습니다: %1").arg(dir));
    return false;
  }
  QDirIterator it(dir, QStringList{QStringLiteral("*.eml")},
                  QDir::Files, QDirIterator::Subdirectories);
  while (it.hasNext()) {
    it.next();
    ++m_scanCount;
  }
  return true;
}

FetchResult EmlFolderSource::fetchSince(qint64 sinceMs,
                                        const FolderPolicy& policy) {
  // An mtime cursor misses files copied in with their old timestamp, so
  // newness is decided by sourceKey (absolute path) dedupe instead.
  Q_UNUSED(sinceMs);
  FetchResult res;
  const QString dir = m_folder.trimmed();
  if (dir.isEmpty()) {
    res.error = QStringLiteral(".eml 폴더가 설정되지 않았습니다.");
    return res;
  }
  const QDir root(dir);
  if (!root.exists()) {
    res.error = QStringLiteral("폴더가 없습니다: %1").arg(dir);
    return res;
  }
  QDirIterator it(dir, QStringList{QStringLiteral("*.eml")},
                  QDir::Files, QDirIterator::Subdirectories);
  while (it.hasNext()) {
    it.next();
    const QFileInfo fi = it.fileInfo();
    const qint64 mtime = fi.lastModified().toMSecsSinceEpoch();
    const QString key = fi.absoluteFilePath();
    if (m_seen && m_seen(key)) {
      continue;
    }
    const QString rel = root.relativeFilePath(fi.absoluteFilePath());
    QString folder = QStringLiteral("INBOX");
    if (rel.contains(QLatin1Char('/'))) {
      const QString dirRel = rel.section(QLatin1Char('/'), 0, -2);
      const QString cfirst =
          canonicalFolderName(dirRel.section(QLatin1Char('/'), 0, 0));
      const bool special = cfirst == QStringLiteral("INBOX") ||
                           cfirst == QStringLiteral("Sent") ||
                           cfirst == QStringLiteral("Deleted");
      folder = special ? cfirst : canonicalFolderName(dirRel);
    }
    if (!folderIncluded(policy, folder)) {
      continue;
    }
    QFile f(fi.absoluteFilePath());
    if (!f.open(QIODevice::ReadOnly)) {
      continue;
    }
    // TOCTOU: 미리 stat한 크기를 믿지 않고 한도+1바이트까지만 읽어 판정한다.
    const QByteArray bytes = f.read(kMaxFileBytes + 1);
    if (bytes.size() > kMaxFileBytes) {
      continue;
    }
    RawMail mail = eml::Parser::parse(bytes, key);
    mail.folder = folder;
    if (mail.sentAt <= 0) {
      mail.sentAt = mtime;
    }
    if (mail.subject.trimmed().isEmpty()) {
      mail.subject = fi.completeBaseName();
    }
    res.mails.append(mail);
  }
  std::sort(res.mails.begin(), res.mails.end(),
            [](const RawMail& a, const RawMail& b) {
              return a.sentAt < b.sentAt;
            });
  return res;
}
