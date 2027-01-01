#include "core/HtmlDark.h"

#include <QColor>
#include <QRegularExpression>

namespace htmldark {
namespace {

QString hexOf(const QColor& c) {
  return QStringLiteral("#%1%2%3")
      .arg(c.red(), 2, 16, QLatin1Char('0'))
      .arg(c.green(), 2, 16, QLatin1Char('0'))
      .arg(c.blue(), 2, 16, QLatin1Char('0'))
      .toUpper();
}

int luminance(const QColor& c) {
  return (299 * c.red() + 587 * c.green() + 114 * c.blue()) / 1000;
}

QColor parseColor(const QString& raw) {
  const QString s = raw.trimmed();
  if (s.isEmpty()) {
    return QColor();
  }
  static const QRegularExpression rgb(
      QStringLiteral("rgba?\\(\\s*(\\d+)\\s*,\\s*(\\d+)\\s*,\\s*(\\d+)"));
  const QRegularExpressionMatch m = rgb.match(s);
  if (m.hasMatch()) {
    return QColor(m.captured(1).toInt(), m.captured(2).toInt(),
                  m.captured(3).toInt());
  }
  return QColor::fromString(s);
}

QString mapBackground(const QColor& c) {
  const int lum = luminance(c);
  if (lum >= 245) {
    return QStringLiteral("#26262B");
  }
  if (lum >= 200) {
    return QStringLiteral("#2B2B30");
  }
  if (lum >= 140) {
    return QStringLiteral("#32323A");
  }
  if (lum < 70) {
    return hexOf(c);
  }
  return hexOf(QColor::fromHslF(c.hslHueF(),
                                qMin(c.hslSaturationF(), 0.35f),
                                qBound(0.10f, c.lightnessF() * 0.30f, 0.22f)));
}

QString mapForeground(const QColor& c) {
  const int lum = luminance(c);
  if (lum <= 90) {
    const QString plain = QStringLiteral("#ECECF2");
    const QString colored = hexOf(QColor::fromHslF(
        c.hslHueF(), qBound(0.55f, c.hslSaturationF(), 0.9f), 0.74f));
    return c.hslSaturation() <= 60 ? plain : colored;
  }
  if (lum <= 170) {
    const QString plain = QStringLiteral("#C9C9D6");
    const QString colored = hexOf(QColor::fromHslF(
        c.hslHueF(), qBound(0.50f, c.hslSaturationF(), 0.9f), 0.70f));
    return c.hslSaturation() <= 60 ? plain : colored;
  }
  return hexOf(c);
}

}  // namespace

QString mapColorValue(const QString& raw, bool background) {
  const QColor c = parseColor(raw);
  if (!c.isValid()) {
    return raw;
  }
  return background ? mapBackground(c) : mapForeground(c);
}

QString mapCssDeclaration(const QString& decl) {
  const int colon = int(decl.indexOf(QLatin1Char(':')));
  if (colon <= 0) {
    return decl;
  }
  const QString prop = decl.left(colon).trimmed();
  const QString val = decl.mid(colon + 1).trimmed();
  const QString p = prop.toLower();
  const bool isColor = p == QStringLiteral("color");
  const bool isBg = p == QStringLiteral("background-color") ||
                    p == QStringLiteral("background");
  const bool isBorder = p.startsWith(QStringLiteral("border")) &&
                        p != QStringLiteral("border-radius");
  if (!isColor && !isBg && !isBorder) {
    return decl;
  }
  const QColor c = parseColor(val);
  if (!c.isValid()) {
    return decl;
  }
  if (isColor) {
    return prop + QStringLiteral(":") + mapForeground(c);
  }
  if (isBg) {
    return prop + QStringLiteral(":") + mapBackground(c);
  }
  const bool light = luminance(c) >= 140;
  const QString border = light ? QStringLiteral("#3C3C46") : hexOf(c);
  return prop + QStringLiteral(":") + border;
}

QString mapStyleAttribute(const QString& style) {
  const QStringList decls = style.split(QLatin1Char(';'));
  QStringList out;
  for (const QString& d : decls) {
    if (!d.trimmed().isEmpty()) {
      out.append(mapCssDeclaration(d));
    }
  }
  return out.join(QStringLiteral("; "));
}

}  // namespace htmldark
