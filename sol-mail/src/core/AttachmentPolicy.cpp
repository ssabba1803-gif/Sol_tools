#include "core/AttachmentPolicy.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include "core/AttachmentKinds.h"
#include "core/TextUtil.h"

namespace {

QStringList dangerousExts() {
  return {QStringLiteral("exe"), QStringLiteral("bat"), QStringLiteral("cmd"),
          QStringLiteral("com"), QStringLiteral("ps1"), QStringLiteral("psm1"),
          QStringLiteral("vbs"), QStringLiteral("vbe"), QStringLiteral("js"),
          QStringLiteral("jse"), QStringLiteral("scr"), QStringLiteral("msi"),
          QStringLiteral("msp"), QStringLiteral("pif"), QStringLiteral("hta"),
          QStringLiteral("cpl"), QStringLiteral("jar"), QStringLiteral("lnk"),
          QStringLiteral("reg"), QStringLiteral("wsf"), QStringLiteral("wsh"),
          QStringLiteral("dll"), QStringLiteral("sys"), QStringLiteral("sh"),
          QStringLiteral("appimage"), QStringLiteral("desktop"),
          // Windows shell / autoplay / virtual disk / installer helpers.
          QStringLiteral("url"), QStringLiteral("chm"), QStringLiteral("msc"),
          QStringLiteral("scf"), QStringLiteral("iso"), QStringLiteral("img"),
          QStringLiteral("vhd"), QStringLiteral("vhdx"), QStringLiteral("inf"),
          QStringLiteral("xll"), QStringLiteral("gadget"),
          QStringLiteral("appref-ms"), QStringLiteral("library-ms"),
          QStringLiteral("search-ms"), QStringLiteral("settingcontent-ms"),
          // Macro-enabled Office documents stay blocked (no confirm path).
          QStringLiteral("docm"), QStringLiteral("dotm"),
          QStringLiteral("xlsm"), QStringLiteral("xltm"),
          QStringLiteral("xlam"), QStringLiteral("xlsb"),
          QStringLiteral("pptm"), QStringLiteral("potm")};
}

QString cleanName(const QString& name) {
  QString n = name;
  while (n.endsWith(QLatin1Char('.')) || n.endsWith(QLatin1Char(' '))) {
    n.chop(1);
  }
  return n;
}

}  // namespace

bool isExecutableAttachment(const QString& name) {
  const QString n = cleanName(name).toLower();
  const QStringList parts = n.split(QLatin1Char('.'), Qt::SkipEmptyParts);
  const QStringList bad = dangerousExts();
  for (int i = 1; i < parts.size(); ++i) {
    if (bad.contains(parts.at(i).trimmed())) {
      return true;
    }
  }
  return false;
}

// OS-open allowlist is extension-only: MIME can never promote a file, so
// x.url / x.chm with a forged application/pdf header stays blocked.
bool attachmentOpenAllowed(const QString& name, const QString& mime) {
  Q_UNUSED(mime);
  if (isExecutableAttachment(name)) {
    return false;
  }
  const AttachKind kind = attachKind(name, QString());
  return kind == AttachKind::Image || kind == AttachKind::Text ||
         kind == AttachKind::Document;
}

QString safeAttachmentFileName(const QString& name, const QString& sha256) {
  QString base =
      textutil::stripBidiControls(cleanName(QFileInfo(name).fileName()));
  base.replace(QLatin1Char('\\'), QLatin1Char('_'));
  base.replace(QLatin1Char('/'), QLatin1Char('_'));
  if (base.isEmpty()) {
    base = QStringLiteral("attachment");
  }
  QString ext;
  const int dot = base.lastIndexOf(QLatin1Char('.'));
  if (dot > 0 && base.size() - dot <= 16) {
    ext = base.mid(dot);
    base = base.left(dot);
  }
  const QString prefix =
      sha256.size() >= 12 ? sha256.left(12) + QLatin1Char('_') : QString();
  const int room = qMax(8, 48 - int(prefix.size()));
  if (base.size() > room) {
    base = base.left(room);
  }
  return prefix + base + ext;
}

bool writeZoneIdentifier(const QString& path) {
#ifdef Q_OS_WIN
  QFile f(path + QStringLiteral(":Zone.Identifier"));
  if (!f.open(QIODevice::WriteOnly)) {
    return false;
  }
  f.write("[ZoneTransfer]\r\nZoneId=3\r\n");
  return f.flush();
#else
  Q_UNUSED(path);
  return false;
#endif
}

bool prepareAttachmentOpen(const QString& attachmentsRoot,
                           const AttachmentRow& row, QString* outPath,
                           QString* error) {
  auto fail = [error](const QString& msg) {
    if (error) {
      *error = msg;
    }
    return false;
  };
  if (row.relPath.isEmpty()) {
    return fail(QStringLiteral("첨부 파일 경로가 없습니다."));
  }
  if (row.compressed) {
    return fail(QStringLiteral(
        "압축된 첨부(.gz)입니다. 압축을 풀어야 열 수 있습니다."));
  }
  if (!attachmentOpenAllowed(row.name, row.mime)) {
    return fail(QStringLiteral(
        "허용되지 않는 첨부 형식이라 열기를 차단했습니다 — 폴더에서 보세요."));
  }
  const QString src = QDir(attachmentsRoot).filePath(row.relPath);
  if (!QFileInfo::exists(src)) {
    return fail(QStringLiteral("첨부 파일을 찾을 수 없습니다."));
  }
  const QString dir =
      QDir(QDir::tempPath()).filePath(QStringLiteral("sol-mail-open"));
  if (!QDir().mkpath(dir)) {
    return fail(QStringLiteral("임시 폴더를 만들 수 없습니다."));
  }
  const QString dest =
      QDir(dir).filePath(safeAttachmentFileName(row.name, row.sha256));
  QFile::remove(dest);
  if (!QFile::copy(src, dest)) {
    return fail(QStringLiteral("임시 사본을 만들지 못했습니다."));
  }
  writeZoneIdentifier(dest);
  if (outPath) {
    *outPath = dest;
  }
  return true;
}
