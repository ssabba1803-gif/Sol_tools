#pragma once

#include <QString>
#include <QVector>

#include "core/MailTypes.h"

// Inline body images (signature / business card / screenshot inserted into the
// HTML with cid:) are rendered inside the mail body and must not be listed as
// attachments. Real attached files - documents, archives and images that the
// body never references - stay visible.
namespace attachvis {

// True when this part is an image the HTML body already shows via cid:.
bool isInlineBodyImage(const QString& mime, const QString& contentId,
                       bool inlineDisp, const QString& bodyHtml);

// True when the HTML body references "cid:<contentId>" (<> stripped).
bool bodyReferencesCid(const QString& bodyHtml, const QString& contentId);

bool isVisiblePart(const RawAttachment& a, const QString& bodyHtml);
bool isVisibleRow(const AttachmentRow& a, const QString& bodyHtml);

// Attachments a user counts as "첨부 N" (inline body images excluded).
QVector<AttachmentRow> visibleRows(const QVector<AttachmentRow>& rows,
                                   const QString& bodyHtml);
int visibleCount(const QVector<RawAttachment>& atts, const QString& bodyHtml);

// Folder label for the message list / preview ("받은편지함" etc.).
QString folderDisplay(const QString& folder);

}  // namespace attachvis
