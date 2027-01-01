#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

// Attribute-level helpers for filterHtmlImages. This regex/scanner layer is
// only a secondary defense: the real file-read barrier is
// MailTextBrowser::loadResource, which denies every non-approved resource.
namespace htmlfilter {

enum class RefKind { None, External, Cid, DataImage, Blocked };

struct AttrSpan {
  QString name;   // lower-cased attribute name
  QString value;  // attribute value without surrounding quotes
  int start = 0;  // offset of the attribute inside the tag
  int length = 0; // length of the "name=value" text
};

struct TagScan {
  bool hasSrc = false;
  bool blocked = false;  // any resource attribute points at a local path
  RefKind srcKind = RefKind::None;
  QString srcValue;
  int srcStart = 0;
  int srcLength = 0;
};

struct UrlTokenResult {
  int blockedExternal = 0;
  QStringList externalUrls;
};

// http(s):// or protocol-relative //host/path
bool isExternalRef(const QString& value);
// Normalizes //host/path to https://host/path for the image loader.
QString refUrl(const QString& value);
RefKind classifyRef(const QString& value);
bool isResourceAttr(const QString& lowerName);
QVector<AttrSpan> parseAttrs(const QString& tag);
TagScan scanTag(const QString& tag);
// Neutralizes every url(...) token that is not remote-approved (or cid /
// data:image) by replacing it with "none".
UrlTokenResult sanitizeUrlTokens(QString* html, bool allowExternal);

}  // namespace htmlfilter
