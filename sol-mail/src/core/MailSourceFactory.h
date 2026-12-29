#pragma once

#include <memory>

#include "core/AppSettings.h"
#include "core/CredentialStore.h"
#include "core/MailSource.h"

std::unique_ptr<IMailSource> createMailSource(const AppSettings& s,
                                              CredentialStore* store = nullptr);
