#include "core/MailSourceFactory.h"

#include "core/ClassicOutlookComSource.h"
#include "core/EmlFolderSource.h"

bool isOutlookComKind(const QString& kind) {
  const QString k = kind.trimmed().toLower();
  return k == QStringLiteral("com") || k == QStringLiteral("outlook_com");
}

std::unique_ptr<IMailSource> createMailSource(const AppSettings& s) {
  const QString kind = s.sourceKind.trimmed().toLower();
  if (isOutlookComKind(kind)) {
    return std::make_unique<ClassicOutlookComSource>();
  }
  return std::make_unique<EmlFolderSource>(s.emlFolder);
}
