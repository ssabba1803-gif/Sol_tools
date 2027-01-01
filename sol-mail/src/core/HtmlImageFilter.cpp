#include "core/HtmlImageFilter.h"

#include <QRegularExpression>

#include "core/HtmlImageFilterDetail.h"

namespace {

const QString kBlockedImg =
    QStringLiteral("<span style=\"color:#7C7C90;\">"
                   "🖼 외부 이미지 차단됨</span>");
const QString kMissingInline =
    QStringLiteral("<span style=\"color:#7C7C90;\">"
                   "[인라인 이미지 없음]</span>");

QString handleExternal(const QString& tag, const QString& src,
                       bool allowExternal, ImageFilterResult* res) {
  res->externalUrls.append(htmlfilter::refUrl(src));
  if (allowExternal) {
    return tag;
  }
  ++res->blockedExternal;
  return kBlockedImg;
}

QString handleCid(const QString& tag, const htmlfilter::TagScan& sc,
                   const QHash<QString, QString>& cidToFile,
                   const QString& cacheKey, ImageFilterResult* res) {
  const QString cid = sc.srcValue.mid(4);
  if (!cidToFile.contains(cid)) {
    return kMissingInline;
  }
  ++res->inlineResolved;
  const QString attr = QStringLiteral("src=\"cid:") + cid +
                       QStringLiteral("?k=") + cacheKey + QLatin1Char('"');
  QString rewritten = tag;
  rewritten.replace(sc.srcStart, sc.srcLength, attr);
  return rewritten;
}

}  // namespace

ImageFilterResult filterHtmlImages(const QHash<QString, QString>& cidToFile,
                                   const QString& html, bool allowExternal,
                                   const QString& cacheKey) {
  ImageFilterResult res;
  QString clean = html;
  static const QRegularExpression scriptRe(
      QStringLiteral("<script[^>]*>.*?</script>"),
      QRegularExpression::CaseInsensitiveOption |
          QRegularExpression::DotMatchesEverythingOption);
  static const QRegularExpression linkRe(
      QStringLiteral("<link[^>]*>"),
      QRegularExpression::CaseInsensitiveOption);
  clean.remove(scriptRe);
  clean.remove(linkRe);
  // CSS url(...) references (style attributes, <style>, background-image).
  const htmlfilter::UrlTokenResult ur =
      htmlfilter::sanitizeUrlTokens(&clean, allowExternal);
  res.blockedExternal += ur.blockedExternal;
  res.externalUrls += ur.externalUrls;
  // Quote-aware: a '>' inside alt="..." must not end the tag early.
  static const QRegularExpression imgRe(
      QStringLiteral("<img\\b(?:[^>\"']|\"[^\"]*\"|'[^']*')*>"),
      QRegularExpression::CaseInsensitiveOption);
  QString out;
  int last = 0;
  auto it = imgRe.globalMatch(clean);
  while (it.hasNext()) {
    const QRegularExpressionMatch m = it.next();
    out += clean.mid(last, int(m.capturedStart()) - last);
    last = int(m.capturedEnd());
    const QString tag = m.captured(0);
    const htmlfilter::TagScan sc = htmlfilter::scanTag(tag);
    if (!sc.hasSrc && !sc.blocked) {
      out += tag;
      continue;
    }
    if (sc.blocked) {
      out += kBlockedImg;
      ++res.blockedExternal;
      continue;
    }
    if (sc.srcKind == htmlfilter::RefKind::External) {
      out += handleExternal(tag, sc.srcValue, allowExternal, &res);
      continue;
    }
    if (sc.srcKind == htmlfilter::RefKind::Cid) {
      out += handleCid(tag, sc, cidToFile, cacheKey, &res);
      continue;
    }
    // data:image/... stays; loadResource decodes it with size caps.
    out += tag;
  }
  out += clean.mid(last);
  res.html = out;
  return res;
}
