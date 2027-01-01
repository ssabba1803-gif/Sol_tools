#include <QRegularExpression>

#include "core/HtmlImageFilterDetail.h"

namespace htmlfilter {

UrlTokenResult sanitizeUrlTokens(QString* html, bool allowExternal) {
  UrlTokenResult res;
  static const QRegularExpression re(
      QStringLiteral("url\\s*\\(\\s*(?:\"([^\"]*)\"|'([^']*)'|([^)\\s]*))"
                     "\\s*\\)"),
      QRegularExpression::CaseInsensitiveOption);
  QString out;
  int last = 0;
  auto it = re.globalMatch(*html);
  while (it.hasNext()) {
    const QRegularExpressionMatch m = it.next();
    const QString val =
        (m.captured(1) + m.captured(2) + m.captured(3)).trimmed();
    const RefKind kind = classifyRef(val);
    const bool keep = kind == RefKind::None || kind == RefKind::Cid ||
                      kind == RefKind::DataImage ||
                      (kind == RefKind::External && allowExternal);
    if (keep) {
      continue;
    }
    out += html->mid(last, int(m.capturedStart()) - last);
    out += QStringLiteral("none");
    last = int(m.capturedEnd());
    if (kind == RefKind::External) {
      ++res.blockedExternal;
      res.externalUrls.append(refUrl(val));
    }
  }
  out += html->mid(last);
  *html = out;
  return res;
}

}  // namespace htmlfilter
