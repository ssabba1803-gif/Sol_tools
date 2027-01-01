#include <QFileInfo>
#include <QStringList>

#include "core/AttachmentPolicy.h"

namespace {

// Legacy Office and archive types: opened only after a confirmation that
// warns about macros and archives. Macro-enabled variants (docm/xlsm/pptm
// ...) are in the blocked list and never reach this confirmation.
QStringList confirmExts() {
  return {QStringLiteral("doc"), QStringLiteral("docx"),
          QStringLiteral("xls"), QStringLiteral("xlsx"),
          QStringLiteral("ppt"), QStringLiteral("pptx"),
          QStringLiteral("zip")};
}

QString cleanExt(const QString& name) {
  QString n = name;
  while (n.endsWith(QLatin1Char('.')) || n.endsWith(QLatin1Char(' '))) {
    n.chop(1);
  }
  return QFileInfo(n).suffix().trimmed().toLower();
}

}  // namespace

bool attachmentOpenNeedsConfirm(const QString& name) {
  const QString ext = cleanExt(name);
  return !ext.isEmpty() && confirmExts().contains(ext);
}

OpenDecision attachmentOpenDecision(const QString& name,
                                    const QString& mime) {
  if (!attachmentOpenAllowed(name, mime)) {
    return OpenDecision::Block;
  }
  if (attachmentOpenNeedsConfirm(name)) {
    return OpenDecision::Confirm;
  }
  return OpenDecision::Allow;
}
