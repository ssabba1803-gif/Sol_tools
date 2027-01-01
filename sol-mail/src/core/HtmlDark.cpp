#include "core/HtmlDark.h"

#include <QRegularExpression>

namespace htmldark {
namespace {

const QString kDarkCss = QStringLiteral(
    "body { background-color:#26262B; color:#ECECF2; }\n"
    "p, div, td, th, li, h1, h2, h3, h4, h5, h6, blockquote {"
    " color:#ECECF2; }\n"
    "a { color:#A78BFA; }\n"
    "th { background-color:#2E2E34; }\n"
    "pre, code { background-color:#1F1F24; color:#D6D6E6; }\n"
    "table { border-color:#3C3C46; }");

const QString kLightCss = QStringLiteral(
    "body { background-color:#FFFFFF; color:#111111; }\n"
    "a { color:#1A56DB; }");

QString attrValue(const QRegularExpressionMatch& am) {
  if (!am.captured(2).isNull()) {
    return am.captured(2);
  }
  if (!am.captured(3).isNull()) {
    return am.captured(3);
  }
  return am.captured(4);
}

QString rewriteColorAttr(const QString& tag, const QRegularExpression& re,
                         const QString& attrName, bool background) {
  QString out;
  int last = 0;
  auto it = re.globalMatch(tag);
  while (it.hasNext()) {
    const QRegularExpressionMatch m = it.next();
    out += tag.mid(last, int(m.capturedStart()) - last);
    const QString mapped = mapColorValue(attrValue(m), background);
    out += attrName + QStringLiteral("=\"") + mapped + QLatin1Char('"');
    last = int(m.capturedEnd());
  }
  out += tag.mid(last);
  return out;
}

QString rewriteStyleAttr(const QString& tag) {
  static const QRegularExpression styleAttr(
      QStringLiteral("style\\s*=\\s*\"([^\"]*)\""),
      QRegularExpression::CaseInsensitiveOption);
  QString out;
  int last = 0;
  auto it = styleAttr.globalMatch(tag);
  while (it.hasNext()) {
    const QRegularExpressionMatch m = it.next();
    out += tag.mid(last, int(m.capturedStart()) - last);
    out += QStringLiteral("style=\"") + mapStyleAttribute(m.captured(1)) +
           QLatin1Char('"');
    last = int(m.capturedEnd());
  }
  out += tag.mid(last);
  return out;
}

QString processTag(const QRegularExpressionMatch& m) {
  static const QRegularExpression bgAttr(
      QStringLiteral("bgcolor\\s*=\\s*(\"([^\"]*)\"|'([^']*)'|([^\\s>]+))"),
      QRegularExpression::CaseInsensitiveOption);
  static const QRegularExpression colorAttr(
      QStringLiteral("\\bcolor\\s*=\\s*(\"([^\"]*)\"|'([^']*)'|([^\\s>]+))"),
      QRegularExpression::CaseInsensitiveOption);
  QString tag = m.captured(0);
  tag = rewriteColorAttr(tag, bgAttr, QStringLiteral("bgcolor"), true);
  tag = rewriteColorAttr(tag, colorAttr, QStringLiteral("color"), false);
  return rewriteStyleAttr(tag);
}

}  // namespace

QString injectStyle(const QString& html, const QString& styleCss) {
  const QString style = QStringLiteral("<style type=\"text/css\">") +
                        styleCss + QStringLiteral("</style>");
  static const QRegularExpression headOpen(
      QStringLiteral("<head[^>]*>"),
      QRegularExpression::CaseInsensitiveOption);
  const QRegularExpressionMatch hm = headOpen.match(html);
  if (hm.hasMatch()) {
    QString out = html;
    out.insert(int(hm.capturedEnd()), style);
    return out;
  }
  static const QRegularExpression htmlOpen(
      QStringLiteral("<html[^>]*>"),
      QRegularExpression::CaseInsensitiveOption);
  const QRegularExpressionMatch om = htmlOpen.match(html);
  if (om.hasMatch()) {
    QString out = html;
    out.insert(int(om.capturedEnd()),
               QStringLiteral("<head><meta charset=\"utf-8\">") + style +
                   QStringLiteral("</head>"));
    return out;
  }
  return QStringLiteral("<html><head><meta charset=\"utf-8\">") + style +
         QStringLiteral("</head><body>") + html +
         QStringLiteral("</body></html>");
}

QString toDarkHtml(const QString& html) {
  static const QRegularExpression tagRe(
      QStringLiteral("<(?![/!])([a-zA-Z][a-zA-Z0-9]*)([^>]*)>"));
  QString out;
  int last = 0;
  auto it = tagRe.globalMatch(html);
  while (it.hasNext()) {
    const QRegularExpressionMatch m = it.next();
    out += html.mid(last, int(m.capturedStart()) - last);
    out += processTag(m);
    last = int(m.capturedEnd());
  }
  out += html.mid(last);
  return injectStyle(out, kDarkCss);
}

QString toLightHtml(const QString& html) {
  return injectStyle(html, kLightCss);
}

}  // namespace htmldark
