#pragma once

#include <QString>

// Converts light e-mail HTML into an eye-friendly dark rendering
// (default preview) and wraps raw HTML for the one-click white original view.
namespace htmldark {

QString injectStyle(const QString& html, const QString& styleCss);
QString toDarkHtml(const QString& html);
QString toLightHtml(const QString& html);
QString mapColorValue(const QString& raw, bool background);
QString mapStyleAttribute(const QString& style);
QString mapCssDeclaration(const QString& decl);

}  // namespace htmldark
