#pragma once

#include <memory>

#include "core/AppSettings.h"
#include "core/CredentialStore.h"
#include "core/MailSource.h"

std::unique_ptr<IMailSource> createMailSource(const AppSettings& s,
                                              CredentialStore* store = nullptr);
// Classic Outlook COM kind ("com"; "outlook_com" accepted as an alias).
bool isOutlookComKind(const QString& kind);
