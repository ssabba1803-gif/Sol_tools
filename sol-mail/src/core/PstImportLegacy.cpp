#include "core/PstImportPort.h"

#include "core/MailDatabase.h"

namespace pstimport {

namespace {
QString legacyPstSourceKey(const QString& stem, const QString& entryId) {
  return QStringLiteral("pst:") + stem + QLatin1Char(':') + entryId;
}
}  // namespace

LegacyCheck legacyCheck(const MailDatabase& db, const QString& stem,
                        const QString& sourceId) {
  LegacyCheck lc;
  lc.prefix = QStringLiteral("pst:") + stem + QLatin1Char(':');
  lc.hasLegacy = db.countSourceKeyPrefix(lc.prefix) > 0;
  if (lc.hasLegacy) {
    lc.ambiguous = db.pstOtherSourceUnder(stem, sourceId);
  }
  return lc;
}

bool skipOrMigrateLegacy(MailDatabase& db, const LegacyCheck& lc,
                         const QString& stem, const QString& newKey,
                         const QString& entryId) {
  if (!lc.hasLegacy) {
    return false;
  }
  const QString oldKey = legacyPstSourceKey(stem, entryId);
  if (!db.hasSourceKey(oldKey)) {
    return false;
  }
  if (!lc.ambiguous) {
    db.renameSourceKey(oldKey, newKey);
  }
  return true;
}

}  // namespace pstimport
