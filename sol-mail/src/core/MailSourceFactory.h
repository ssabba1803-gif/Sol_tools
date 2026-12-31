#pragma once

#include <memory>

#include "core/AppSettings.h"
#include "core/MailSource.h"

// Classic Outlook COM ("com", "outlook_com" alias) or .eml folder only.
std::unique_ptr<IMailSource> createMailSource(const AppSettings& s);
bool isOutlookComKind(const QString& kind);
