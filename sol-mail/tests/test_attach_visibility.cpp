#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QLabel>
#include <QTemporaryDir>

#include "Check.h"
#include "core/AttachmentVisibility.h"
#include "core/MailDatabase.h"
#include "core/MailImporter.h"
#include "ui/AttachmentPanel.h"

namespace {

RawAttachment part(const QString& name, const QString& mime,
                   const QString& contentId, bool inlineDisp,
                   const QByteArray& data) {
  RawAttachment a;
  a.name = name;
  a.mime = mime;
  a.contentId = contentId;
  a.inlineDisp = inlineDisp;
  a.data = data;
  return a;
}

RawMail mail(const QString& key, const QString& html,
             const QVector<RawAttachment>& atts) {
  RawMail m;
  m.sourceKey = key;
  m.subject = QStringLiteral("첨부 판별");
  m.fromName = QStringLiteral("김과장");
  m.fromAddr = QStringLiteral("kim@corp.com");
  m.to = QStringList{QStringLiteral("나 <me@corp.com>")};
  m.sentAt = QDateTime::currentMSecsSinceEpoch();
  m.folder = QStringLiteral("INBOX");
  m.bodyHtml = html;
  m.bodyText = QStringLiteral("본문");
  m.attachments = atts;
  return m;
}

}  // namespace

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  // Signature / business card / screenshot embedded with cid: inside the
  // body: rendered in the body, never counted as an attachment.
  const QString html =
      QStringLiteral("<p>안녕하세요</p><img src=\"cid:card001\">"
                     "<p><img src=\"cid:sign01\"></p>");
  CHECK(attachvis::bodyReferencesCid(html, QStringLiteral("<card001>")));
  CHECK(!attachvis::bodyReferencesCid(html, QStringLiteral("other")));
  CHECK(attachvis::isInlineBodyImage(QStringLiteral("image/png"),
                                     QStringLiteral("card001"), false, html));
  // An image attached as a file (no Content-ID) is a real attachment.
  CHECK(!attachvis::isInlineBodyImage(QStringLiteral("image/png"), QString(),
                                      false, html));
  // Inline disposition image with a Content-ID that the body does not use
  // (e.g. a signature the sender removed) is still not an attachment.
  CHECK(attachvis::isInlineBodyImage(QStringLiteral("image/jpeg"),
                                     QStringLiteral("sign9"), true, html));
  // A document is never treated as an inline body image.
  CHECK(!attachvis::isInlineBodyImage(QStringLiteral("application/pdf"),
                                      QStringLiteral("card001"), true, html));
  const QVector<RawAttachment> atts{
      part(QStringLiteral("card.png"), QStringLiteral("image/png"),
           QStringLiteral("card001"), true, QByteArrayLiteral("CARD")),
      part(QStringLiteral("sign.png"), QStringLiteral("image/png"),
           QStringLiteral("sign01"), true, QByteArrayLiteral("SIGN")),
      part(QStringLiteral("screenshot.jpg"), QStringLiteral("image/jpeg"),
           QString(), false, QByteArrayLiteral("SHOT")),
      part(QStringLiteral("report.pdf"), QStringLiteral("application/pdf"),
           QString(), false, QByteArrayLiteral("%PDF"))};
  CHECK(attachvis::visibleCount(atts, html) == 2);
  const QStringList names = [&atts, &html]() {
    QStringList out;
    for (const RawAttachment& a : atts) {
      if (attachvis::isVisiblePart(a, html)) {
        out.append(a.name);
      }
    }
    return out;
  }();
  CHECK(names.contains(QStringLiteral("screenshot.jpg")));
  CHECK(names.contains(QStringLiteral("report.pdf")));
  CHECK(!names.contains(QStringLiteral("card.png")));

  CHECK(attachvis::folderDisplay(QStringLiteral("INBOX")) ==
        QStringLiteral("받은편지함"));
  CHECK(attachvis::folderDisplay(QStringLiteral("Deleted")) ==
        QStringLiteral("지운편지함"));
  CHECK(attachvis::folderDisplay(QStringLiteral("PST/Old/받은편지함")) ==
        QStringLiteral("PST/Old/받은편지함"));

  // DB has_attach counts only real attachments -> the 📎 badge and the
  // [첨부] filter agree with the panel.
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  AttachmentStore store(tmp.path() + "/attachments");
  MailDatabase db;
  QString err;
  CHECK(db.open(tmp.path() + "/mail.db", &err));
  MailImporter imp(db, store);
  const RawMail onlyInline = mail(
      QStringLiteral("k-inline"), html,
      {part(QStringLiteral("card.png"), QStringLiteral("image/png"),
            QStringLiteral("card001"), true, QByteArrayLiteral("CARD")),
       part(QStringLiteral("sign.png"), QStringLiteral("image/png"),
            QStringLiteral("sign01"), true, QByteArrayLiteral("SIGN"))});
  const RawMail withFile = mail(
      QStringLiteral("k-file"), html,
      {part(QStringLiteral("card.png"), QStringLiteral("image/png"),
            QStringLiteral("card001"), true, QByteArrayLiteral("CARD")),
       part(QStringLiteral("shot.jpg"), QStringLiteral("image/jpeg"),
            QString(), false, QByteArrayLiteral("SHOT"))});
  const ImportStats s1 = imp.importMail(onlyInline, 1);
  CHECK(s1.mailId > 0 && !db.getMail(s1.mailId).row.hasAttach);
  const ImportStats s2 = imp.importMail(withFile, 1);
  CHECK(s2.mailId > 0 && db.getMail(s2.mailId).row.hasAttach);
  MailQuery q;
  q.hasAttach = true;
  CHECK(db.listMails(q).size() == 1);
  // Inline images are still stored and still render inside the body.
  const MailDetail d = db.getMail(s2.mailId);
  CHECK(d.attachments.size() == 2);
  const QVector<AttachmentRow> rows = attachvis::visibleRows(d.attachments,
                                                             d.bodyHtml);
  CHECK(rows.size() == 1 && rows.first().name == QStringLiteral("shot.jpg"));
  // Attachment panel shows only the real file as a chip.
  AttachmentPanel panel;
  panel.setAttachments(d.attachments, tmp.path() + "/attachments",
                       d.bodyHtml);
  CHECK(panel.chipCount() == 1);
  CHECK(panel.chipForName(QStringLiteral("shot.jpg")) != nullptr);
  CHECK(panel.chipForName(QStringLiteral("card.png")) == nullptr);
  CHECK(panel.titleLabel()->text() == QStringLiteral("첨부 1"));
  db.close();
  return finishTest("sol_attach_tests");
}
