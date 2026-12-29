#include "core/MailSourceFactory.h"

#include "core/ClassicOutlookComSource.h"
#include "core/EmlFolderSource.h"
#include "core/ImapSource.h"

std::unique_ptr<IMailSource> createMailSource(const AppSettings& s,
                                              CredentialStore* store) {
  const QString kind = s.sourceKind.trimmed().toLower();
  if (kind == QStringLiteral("com")) {
    return std::make_unique<ClassicOutlookComSource>();
  }
  if (kind == QStringLiteral("imap")) {
    return std::make_unique<ImapSource>(s.imapHost, s.imapPort,
                                        s.imapSecurity, s.imapUser, store);
  }
  return std::make_unique<EmlFolderSource>(s.emlFolder);
}
