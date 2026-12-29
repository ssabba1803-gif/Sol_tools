#pragma once

#include <QHash>
#include <QString>
#include <QStringList>

struct ImageFilterResult {
  QString html;
  int blockedExternal = 0;
  int inlineResolved = 0;
  QStringList externalUrls;
};

// Removes scripts and blocks remote tracking images unless allowExternal.
// Inline cid: images are mapped to local files via cidToFile and get a
// per-mail cache key so the rich text engine does not reuse stale images.
ImageFilterResult filterHtmlImages(const QHash<QString, QString>& cidToFile,
                                   const QString& html, bool allowExternal,
                                   const QString& cacheKey);
