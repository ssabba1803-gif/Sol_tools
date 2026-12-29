#include "core/HtmlImageFilter.h"

#include <QRegularExpression>

namespace {

const QString kBlockedImg =
    QStringLiteral("<span style=\"color:#7C7C90;\">"
                   "🖼 외부 이미지 차단됨</span>");
const QString kMissingInline =
    QStringLiteral("<span style=\"color:#7C7C90;\">"
                   "[인라인 이미지 없음]</span>");

QString srcValue(const QRegularExpressionMatch& m) {
  if (!m.captured(1).isNull()) {
    return m.captured(1);
  }
  if (!m.captured(2).isNull()) {
    return m.captured(2);
  }
  return m.captured(3);
}

QString externalUrl(const QString& src) {
  if (src.startsWith(QStringLiteral("//"))) {
    return QStringLiteral("https:") + src;
  }
  return src;
}

QString handleExternal(const QString& tag, const QString& src,
                       bool allowExternal, ImageFilterResult* res) {
  res->externalUrls.append(externalUrl(src));
  if (allowExternal) {
    return tag;
  }
  ++res->blockedExternal;
  return kBlockedImg;
}

QString handleCid(const QString& tag, const QString& src,
                   const QRegularExpressionMatch& sm,
                   const QHash<QString, QString>& cidToFile,
                   const QString& cacheKey, ImageFilterResult* res) {
  const QString cid = src.mid(4);
  if (!cidToFile.contains(cid)) {
    return kMissingInline;
  }
  ++res->inlineResolved;
  const QString newSrc =
      QStringLiteral("cid:") + cid + QStringLiteral("?k=") + cacheKey;
  QString rewritten = tag;
  rewritten.replace(int(sm.capturedStart()), int(sm.capturedLength()),
                    QStringLiteral("src=\"") + newSrc + QLatin1Char('"'));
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
  static const QRegularExpression imgRe(
      QStringLiteral("<img\\b[^>]*>"),
      QRegularExpression::CaseInsensitiveOption);
  static const QRegularExpression srcRe(
      QStringLiteral("\\bsrc\\s*=\\s*(?:\"([^\"]*)\"|'([^']*)'|([^\\s>]+))"),
      QRegularExpression::CaseInsensitiveOption);
  QString out;
  int last = 0;
  auto it = imgRe.globalMatch(clean);
  while (it.hasNext()) {
    const QRegularExpressionMatch m = it.next();
    out += clean.mid(last, int(m.capturedStart()) - last);
    last = int(m.capturedEnd());
    const QString tag = m.captured(0);
    const QRegularExpressionMatch sm = srcRe.match(tag);
    if (!sm.hasMatch()) {
      out += tag;
      continue;
    }
    const QString src = srcValue(sm).trimmed();
    const bool external = src.startsWith(QStringLiteral("http://"),
                                         Qt::CaseInsensitive) ||
                          src.startsWith(QStringLiteral("https://"),
                                         Qt::CaseInsensitive) ||
                          src.startsWith(QStringLiteral("//"));
    if (external) {
      out += handleExternal(tag, src, allowExternal, &res);
      continue;
    }
    if (src.startsWith(QStringLiteral("cid:"), Qt::CaseInsensitive)) {
      out += handleCid(tag, src, sm, cidToFile, cacheKey, &res);
      continue;
    }
    if (src.startsWith(QStringLiteral("data:"), Qt::CaseInsensitive)) {
      out += tag;
      continue;
    }
    out += kBlockedImg;
    ++res.blockedExternal;
  }
  out += clean.mid(last);
  res.html = out;
  return res;
}
