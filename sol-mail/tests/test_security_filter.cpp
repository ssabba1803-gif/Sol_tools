#include <QString>

#include "Check.h"
#include "core/HtmlImageFilter.h"

namespace {

const QString kBlocked = QStringLiteral("외부 이미지 차단됨");

ImageFilterResult run(const QString& html, bool allowExternal) {
  const QHash<QString, QString> cid{{QStringLiteral("fig1"),
                                     QStringLiteral("/tmp/fig1.png")}};
  return filterHtmlImages(cid, html, allowExternal, QStringLiteral("7"));
}

void localPathCases() {
  // 1) alt=">" used to end the tag early and let src survive.
  const ImageFilterResult altGt =
      run(QStringLiteral("<p><img alt=\">\" src=\"C:\\secret.png\"></p>"),
          false);
  CHECK(altGt.html.contains(kBlocked));
  CHECK(!altGt.html.contains(QStringLiteral("secret.png")));
  // 2) data-src="data:x" disguised the real src="local".
  const ImageFilterResult dataSrc = run(
      QStringLiteral("<img data-src=\"data:x\" src=\"C:\\secret.png\">"),
      false);
  CHECK(dataSrc.html.contains(kBlocked));
  CHECK(!dataSrc.html.contains(QStringLiteral("secret.png")));
  // 3) style background-image url(local).
  const ImageFilterResult bg = run(
      QStringLiteral("<table style=\"background-image:url(C:\\secret.png)\">"
                     "<tr><td>x</td></tr></table>"),
      false);
  CHECK(!bg.html.contains(QStringLiteral("secret.png")));
  CHECK(bg.html.contains(QStringLiteral("background-image:none")));
  // 4) file://, UNC and relative local paths.
  const QStringList locals = {
      QStringLiteral("<img src=\"file:///etc/passwd\">"),
      QStringLiteral("<img src=\"\\\\127.0.0.1\\share\\x.png\">"),
      QStringLiteral("<img src=\"..\\..\\x.png\">"),
      QStringLiteral("<img src=\"C:/Users/me/x.png\">")};
  for (const QString& html : locals) {
    const ImageFilterResult r = run(html, false);
    CHECK(r.html.contains(kBlocked));
    CHECK(!r.html.contains(QStringLiteral("x.png")));
    CHECK(!r.html.contains(QStringLiteral("passwd")));
  }
  // 5) protocol-relative //host is external and reported to the loader.
  const ImageFilterResult proto =
      run(QStringLiteral("<img src=\"//127.0.0.1/share/x.png\">"), false);
  CHECK(proto.html.contains(kBlocked));
  CHECK(proto.blockedExternal == 1);
  CHECK(proto.externalUrls.size() == 1);
  CHECK(proto.externalUrls.value(0) ==
        QStringLiteral("https://127.0.0.1/share/x.png"));
}

void remoteAndAllowedCases() {
  // 6) remote CSS url is blocked until external images are allowed.
  const QString bgRemote =
      QStringLiteral("<table style=\"background-image:"
                     "url(http://track.example.com/b.png)\">"
                     "<tr><td>x</td></tr></table>");
  const ImageFilterResult r1 = run(bgRemote, false);
  CHECK(r1.blockedExternal == 1);
  CHECK(!r1.html.contains(QStringLiteral("track.example.com")));
  const ImageFilterResult r2 = run(bgRemote, true);
  CHECK(r2.blockedExternal == 0);
  CHECK(r2.html.contains(QStringLiteral("track.example.com")));
  // 7) Legitimate cid and data:image still pass through.
  const ImageFilterResult okCid =
      run(QStringLiteral("<img src=\"cid:fig1\" width=\"340\">"), false);
  CHECK(okCid.inlineResolved == 1);
  CHECK(okCid.html.contains(QStringLiteral("cid:fig1?k=7")));
  CHECK(okCid.html.contains(QStringLiteral("width=\"340\"")));
  const ImageFilterResult okData =
      run(QStringLiteral("<img src=\"data:image/png;base64,AAAA\">"), false);
  CHECK(okData.html.contains(QStringLiteral("data:image/png;base64,AAAA")));
  CHECK(okData.blockedExternal == 0);
}

}  // namespace

int runSecurityFilterChecks() {
  localPathCases();
  remoteAndAllowedCases();
  return g_failures;
}
