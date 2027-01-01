#pragma once

#include <QString>

#include "core/MailTypes.h"

// True for names whose (any) extension can execute or auto-run on Windows:
// .exe/.bat/.cmd/.ps1/.vbs/.js/.scr/.msi/... and double extensions like
// "invoice.pdf.exe". Trailing dots/spaces never hide the extension.
bool isExecutableAttachment(const QString& name);
// Open policy: only allowlisted image/text/document kinds may be opened.
// Only the extension decides (MIME is ignored); everything else (unknown /
// executable / macro) is blocked from direct opening.
bool attachmentOpenAllowed(const QString& name, const QString& mime);
enum class OpenDecision { Block, Confirm, Allow };
// doc/docx/xls/xlsx/ppt/pptx/zip ask once more before the OS opens them
// (macro / archive warning). Macro-enabled types are blocked, not confirmed.
bool attachmentOpenNeedsConfirm(const QString& name);
OpenDecision attachmentOpenDecision(const QString& name, const QString& mime);
// Builds a temp-file name that keeps the extension intact while truncating
// only the base (prevents ".exe" loss when a long name is shortened).
QString safeAttachmentFileName(const QString& name, const QString& sha256);
// Windows: marks the file with Zone.Identifier (ZoneId=3). Non-Windows
// ignores the call and returns false.
bool writeZoneIdentifier(const QString& path);
// Policy-checked open helper: copies an allowed, uncompressed attachment to
// a neutral temp copy and returns its path in *outPath.
bool prepareAttachmentOpen(const QString& attachmentsRoot,
                           const AttachmentRow& row, QString* outPath,
                           QString* error);
