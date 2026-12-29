#include <QFile>
#include <QTemporaryDir>

#include "Check.h"
#include "SampleMails.h"
#include "core/AttachmentKinds.h"
#include "core/HtmlDark.h"
#include "core/HtmlImageFilter.h"
#include "ui/MailTextBrowser.h"

int runRenderChecks() {
  const QString raw = sample::richHtml();
  const QString dark = htmldark::toDarkHtml(raw);
  {
    const int i = dark.indexOf(QStringLiteral("김과장님"));
    std::cout << "DARKSNIP: " << dark.mid(i - 260, 520).toStdString() << "\n";
  }
  CHECK(dark.contains(QStringLiteral("<style")));
  CHECK(dark.contains(QStringLiteral("#E4E4EE")));
  CHECK(dark.contains(QStringLiteral("#18181B")));
  CHECK(!dark.contains(QStringLiteral("#ffffff"), Qt::CaseInsensitive));
  CHECK(!dark.contains(QStringLiteral("#000000"), Qt::CaseInsensitive));
  CHECK(htmldark::mapColorValue(QStringLiteral("#000000"), false) ==
        QStringLiteral("#E4E4EE"));
  CHECK(htmldark::mapColorValue(QStringLiteral("#ffffff"), true) ==
        QStringLiteral("#18181B"));
  CHECK(htmldark::mapColorValue(QStringLiteral("#f0f0f0"), true) ==
        QStringLiteral("#1F1F28"));
  CHECK(htmldark::mapColorValue(QStringLiteral("rgb(0,0,0)"), false) ==
        QStringLiteral("#E4E4EE"));
  CHECK(htmldark::mapColorValue(QStringLiteral("inherit"), false) ==
        QStringLiteral("inherit"));
  const QString light = htmldark::toLightHtml(raw);
  CHECK(light.contains(QStringLiteral("background-color:#ffffff")));
  CHECK(light.contains(QStringLiteral("color:#000000")));
  CHECK(light.contains(QStringLiteral("background-color:#FFFFFF")));
  CHECK(htmldark::injectStyle(QStringLiteral("<p>x</p>"),
                              QStringLiteral("body{color:red}"))
            .contains(QStringLiteral("<head>")));

  QHash<QString, QString> cid;
  cid.insert(QStringLiteral("fig1"), QStringLiteral("/tmp/fig1.png"));
  const ImageFilterResult blocked =
      filterHtmlImages(cid, raw, false, QStringLiteral("5"));
  CHECK(blocked.blockedExternal == 1);
  CHECK(blocked.inlineResolved == 1);
  CHECK(!blocked.html.contains(QStringLiteral("track.example.com")));
  CHECK(blocked.html.contains(QStringLiteral("외부 이미지 차단됨")));
  CHECK(blocked.html.contains(QStringLiteral("cid:fig1?k=5")));
  CHECK(blocked.externalUrls.size() == 1);
  const ImageFilterResult allowed =
      filterHtmlImages(cid, raw, true, QStringLiteral("5"));
  CHECK(allowed.blockedExternal == 0);
  CHECK(allowed.html.contains(QStringLiteral("track.example.com")));
  const ImageFilterResult missing = filterHtmlImages(
      {}, QStringLiteral("<img src=\"cid:none\"><script>x()</script>"), false,
      QStringLiteral("1"));
  CHECK(missing.html.contains(QStringLiteral("[인라인 이미지 없음]")));
  CHECK(!missing.html.contains(QStringLiteral("<script")));

  CHECK(attachKind(QStringLiteral("a.png"), QString()) == AttachKind::Image);
  CHECK(attachKind(QStringLiteral("b.jpg"), QString()) == AttachKind::Image);
  CHECK(attachKind(QStringLiteral("log.txt"), QString()) == AttachKind::Text);
  CHECK(attachKind(QStringLiteral("notes.v"), QStringLiteral("text/plain")) ==
        AttachKind::Text);
  CHECK(attachKind(QStringLiteral("readme.md"), QString()) ==
        AttachKind::Text);
  CHECK(attachKind(QStringLiteral("report.pdf"), QString()) ==
        AttachKind::Document);
  CHECK(attachKind(QStringLiteral("deck.pptx"), QString()) ==
        AttachKind::Document);
  CHECK(attachKind(QStringLiteral("sheet.xlsx"), QString()) ==
        AttachKind::Document);
  CHECK(attachKind(QStringLiteral("blob.bin"), QStringLiteral("a/b")) ==
        AttachKind::Other);
  QTemporaryDir tmp;
  const QString txtPath = tmp.path() + "/sample.log";
  QFile f(txtPath);
  CHECK(f.open(QIODevice::WriteOnly));
  f.write(QByteArray("라인1 한글 로그\nline2\n"));
  f.close();
  bool truncated = false;
  const QString head = readTextHead(txtPath, 64, &truncated);
  CHECK(head.contains(QStringLiteral("라인1 한글")) && !truncated);
  readTextHead(txtPath, 5, &truncated);
  CHECK(truncated);
  CHECK(readTextHead(tmp.path() + "/missing.txt").isEmpty());
  CHECK(MailTextBrowser::allowedExternal(QUrl("https://example.com/a")));
  CHECK(MailTextBrowser::allowedExternal(QUrl("http://example.com")));
  CHECK(MailTextBrowser::allowedExternal(QUrl("mailto:me@corp.com")));
  CHECK(!MailTextBrowser::allowedExternal(QUrl("file:///etc/passwd")));
  CHECK(!MailTextBrowser::allowedExternal(QUrl("javascript:alert(1)")));
  CHECK(!MailTextBrowser::allowedExternal(QUrl("data:text/html,hi")));
  return g_failures;
}
