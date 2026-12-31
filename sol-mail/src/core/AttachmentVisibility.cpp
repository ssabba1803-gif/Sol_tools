#include "core/AttachmentVisibility.h"

namespace attachvis {

namespace {

QString stripAngle(QString v) {
  v = v.trimmed();
  if (v.startsWith(QLatin1Char('<')) && v.endsWith(QLatin1Char('>'))) {
    v = v.mid(1, v.size() - 2);
  }
  return v.trimmed();
}

bool isImageMime(const QString& mime) {
  return mime.trimmed().startsWith(QStringLiteral("image/"),
                                   Qt::CaseInsensitive);
}

}  // namespace

bool bodyReferencesCid(const QString& bodyHtml, const QString& contentId) {
  const QString cid = stripAngle(contentId);
  if (cid.isEmpty() || bodyHtml.isEmpty()) {
    return false;
  }
  return bodyHtml.contains(QStringLiteral("cid:") + cid,
                           Qt::CaseInsensitive);
}

bool isInlineBodyImage(const QString& mime, const QString& contentId,
                       bool inlineDisp, const QString& bodyHtml) {
  if (!isImageMime(mime)) {
    return false;
  }
  const QString cid = stripAngle(contentId);
  if (cid.isEmpty()) {
    // No Content-ID: a plain attached image file the user really sent.
    return false;
  }
  if (bodyReferencesCid(bodyHtml, cid)) {
    return true;
  }
  // Inline-disposition image with a Content-ID (signature / business card)
  // that the body no longer references is still not a real attachment.
  return inlineDisp;
}

bool isVisiblePart(const RawAttachment& a, const QString& bodyHtml) {
  return !isInlineBodyImage(a.mime, a.contentId, a.inlineDisp, bodyHtml);
}

bool isVisibleRow(const AttachmentRow& a, const QString& bodyHtml) {
  return !isInlineBodyImage(a.mime, a.contentId, a.isInline, bodyHtml);
}

QVector<AttachmentRow> visibleRows(const QVector<AttachmentRow>& rows,
                                   const QString& bodyHtml) {
  QVector<AttachmentRow> out;
  for (const AttachmentRow& a : rows) {
    if (isVisibleRow(a, bodyHtml)) {
      out.append(a);
    }
  }
  return out;
}

int visibleCount(const QVector<RawAttachment>& atts, const QString& bodyHtml) {
  int n = 0;
  for (const RawAttachment& a : atts) {
    if (isVisiblePart(a, bodyHtml)) {
      ++n;
    }
  }
  return n;
}

QString folderDisplay(const QString& folder) {
  if (folder.compare(QStringLiteral("INBOX"), Qt::CaseInsensitive) == 0) {
    return QStringLiteral("받은편지함");
  }
  if (folder.compare(QStringLiteral("Sent"), Qt::CaseInsensitive) == 0) {
    return QStringLiteral("보낸편지함");
  }
  if (folder.compare(QStringLiteral("Deleted"), Qt::CaseInsensitive) == 0) {
    return QStringLiteral("지운편지함");
  }
  return folder;
}

}  // namespace attachvis
