#include "core/AttachmentKinds.h"

#include <QFile>
#include <QFileInfo>
#include <QStringDecoder>

namespace {

bool extIn(const QString& name, const QStringList& exts) {
  const QString suffix =
      QFileInfo(name).suffix().trimmed().toLower();
  return !suffix.isEmpty() && exts.contains(suffix);
}

QStringList textExts() {
  return {QStringLiteral("txt"), QStringLiteral("log"), QStringLiteral("v"),
          QStringLiteral("sv"), QStringLiteral("svh"), QStringLiteral("md"),
          QStringLiteral("csv"), QStringLiteral("c"), QStringLiteral("h"),
          QStringLiteral("cpp"), QStringLiteral("hpp"),
          QStringLiteral("json"), QStringLiteral("ini"),
          QStringLiteral("rpt"), QStringLiteral("cfg"),
          QStringLiteral("xml"), QStringLiteral("yaml"),
          QStringLiteral("yml"), QStringLiteral("py"), QStringLiteral("sh")};
}

QStringList docExts() {
  return {QStringLiteral("pdf"), QStringLiteral("pptx"),
          QStringLiteral("xlsx"), QStringLiteral("docx"),
          QStringLiteral("ppt"), QStringLiteral("xls"), QStringLiteral("doc"),
          QStringLiteral("hwp"), QStringLiteral("hwpx"),
          QStringLiteral("odt"), QStringLiteral("ods"),
          QStringLiteral("zip")};
}

}  // namespace

AttachKind attachKind(const QString& name, const QString& mime) {
  if (extIn(name, {QStringLiteral("png"), QStringLiteral("jpg"),
                   QStringLiteral("jpeg"), QStringLiteral("bmp"),
                   QStringLiteral("gif"), QStringLiteral("webp")})) {
    return AttachKind::Image;
  }
  const QString m = mime.trimmed().toLower();
  if (m.startsWith(QStringLiteral("image/"))) {
    return AttachKind::Image;
  }
  if (extIn(name, textExts())) {
    return AttachKind::Text;
  }
  if (extIn(name, docExts()) || m == QStringLiteral("application/pdf")) {
    return AttachKind::Document;
  }
  return AttachKind::Other;
}

QString attachKindLabel(AttachKind kind) {
  if (kind == AttachKind::Image) {
    return QStringLiteral("이미지");
  }
  if (kind == AttachKind::Text) {
    return QStringLiteral("텍스트");
  }
  if (kind == AttachKind::Document) {
    return QStringLiteral("문서");
  }
  return QStringLiteral("파일");
}

QString readTextHead(const QString& absPath, int maxBytes, bool* truncated) {
  if (truncated) {
    *truncated = false;
  }
  QFile f(absPath);
  if (!f.open(QIODevice::ReadOnly)) {
    return QString();
  }
  const QByteArray data = f.read(maxBytes + 1);
  const bool over = data.size() > maxBytes;
  if (over && truncated) {
    *truncated = true;
  }
  const QByteArray head = data.left(maxBytes);
  QStringDecoder utf8(QStringDecoder::Utf8);
  const QString text = utf8(head);
  if (!utf8.hasError()) {
    return text;
  }
  QStringDecoder cp949("CP949");
  if (cp949.isValid()) {
    return cp949(head);
  }
  return QString::fromLocal8Bit(head);
}
