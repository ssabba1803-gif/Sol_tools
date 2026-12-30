#include <QApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>

#include "Check.h"
#include "core/ChatStore.h"
#include "core/ImagePayload.h"
#include "core/PromptBuilder.h"
#include "ui/ImagePayloadUi.h"

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  QImage img(8, 8, QImage::Format_ARGB32);
  img.fill(QColor(200, 30, 30));
  const QByteArray png = imagex::encodePng(img);
  CHECK(png.startsWith("\x89PNG"));
  const QString url = imagex::dataUrl(png);
  CHECK(url.startsWith(QStringLiteral("data:image/png;base64,")));
  CHECK(QByteArray::fromBase64(url.mid(22).toLatin1()) == png);
  CHECK(imagex::encodePng(QImage()).isEmpty());
  CHECK(imagex::chipLabel(2, 2048).contains(QStringLiteral("이미지 2")));
  CHECK(imagex::chipLabel(2, 2048).contains(QStringLiteral("2.0 KB")));
  CHECK(imagex::fileChipLabel(QStringLiteral("a.png"), 2048) ==
        QStringLiteral("🖼 a.png (2.0 KB)"));

  // Text-only user content stays a plain string.
  const QJsonValue plain = imagex::userContent(QStringLiteral("안녕"), {});
  CHECK(plain.isString());
  CHECK(plain.toString() == QStringLiteral("안녕"));
  // With images: text part + image_url part.
  const QJsonValue multi =
      imagex::userContent(QStringLiteral("이거 봐"), { url });
  CHECK(multi.isArray());
  const QJsonArray parts = multi.toArray();
  CHECK(parts.size() == 2);
  CHECK(parts.at(0).toObject().value(QStringLiteral("type")).toString() ==
        QStringLiteral("text"));
  CHECK(parts.at(0).toObject().value(QStringLiteral("text")).toString() ==
        QStringLiteral("이거 봐"));
  CHECK(parts.at(1).toObject().value(QStringLiteral("type")).toString() ==
        QStringLiteral("image_url"));
  CHECK(parts.at(1)
            .toObject()
            .value(QStringLiteral("image_url"))
            .toObject()
            .value(QStringLiteral("url"))
            .toString() == url);

  // Chat body: text-only messages keep string content; image turns use the
  // multimodal array (OpenAI-compatible).
  AppSettings s;
  s.baseUrl = QStringLiteral("http://h/v1");
  const QJsonObject body1 = api::buildBodyWithSystem(
      s, QStringLiteral("sys"),
      { ChatMessage{QStringLiteral("user"), QStringLiteral("hello"), {}} });
  const QJsonArray m1 = body1.value(QStringLiteral("messages")).toArray();
  CHECK(m1.at(1).toObject().value(QStringLiteral("content")).isString());
  CHECK(m1.at(1).toObject().value(QStringLiteral("content")).toString() ==
        QStringLiteral("hello"));
  const QJsonObject body2 = api::buildBodyWithSystem(
      s, QStringLiteral("sys"),
      { ChatMessage{QStringLiteral("user"), QStringLiteral("look"), { url }} });
  const QJsonArray m2 = body2.value(QStringLiteral("messages")).toArray();
  const QJsonValue c2 = m2.at(1).toObject().value(QStringLiteral("content"));
  CHECK(c2.isArray());
  CHECK(c2.toArray().size() == 2);
  CHECK(c2.toArray().at(1).toObject().value(QStringLiteral("type"))
            .toString() == QStringLiteral("image_url"));

  // Pending marker round-trip + thumbnail icon.
  const QString pending = imagex::pendingMarker(url);
  QString back;
  CHECK(imagex::isImagePending(pending, &back));
  CHECK(back == url);
  CHECK(!imagex::isImagePending(QStringLiteral("plain text"), &back));
  CHECK(!imagex::chipIcon(pending).isNull());
  CHECK(imagex::chipIcon(QStringLiteral("plain text")).isNull());

  // Only data:image URLs are accepted and at most kMaxImages are kept.
  const QJsonValue mixed = imagex::userContent(
      QStringLiteral("x"),
      {QStringLiteral("https://evil/x.png"), url, url, url, url, url});
  CHECK(mixed.isArray() && mixed.toArray().size() == 1 + imagex::kMaxImages);
  const QJsonValue none = imagex::userContent(
      QStringLiteral("plain"), {QStringLiteral("http://a/b.png")});
  CHECK(none.isString() && none.toString() == QStringLiteral("plain"));
  // encodeForChat caps the PNG size; corrupt/missing/huge files load null.
  QTemporaryDir idir;
  CHECK(idir.isValid());
  const QByteArray enc = imagex::encodeForChat(img);
  CHECK(!enc.isEmpty() && enc.size() <= imagex::kMaxEncodedBytes);
  CHECK(imagex::encodeForChat(QImage()).isEmpty());
  CHECK(imagex::loadImageFile(idir.path() + QStringLiteral("/no.png"))
            .isNull());
  QFile bad(idir.path() + QStringLiteral("/bad.png"));
  CHECK(bad.open(QIODevice::WriteOnly));
  bad.write("not a png");
  bad.close();
  CHECK(imagex::loadImageFile(bad.fileName()).isNull());
  QFile huge(idir.path() + QStringLiteral("/huge.png"));
  CHECK(huge.open(QIODevice::WriteOnly));
  CHECK(huge.resize(imagex::kMaxSourceFileBytes + 1));
  huge.close();
  CHECK(imagex::loadImageFile(huge.fileName()).isNull());

  // ChatStore keeps image attachments across save/load.
  QTemporaryDir dir;
  CHECK(dir.isValid());
  ChatStore store(dir.path());
  Conversation conv = store.create();
  conv.title = QStringLiteral("img");
  conv.updated = QDateTime::currentDateTime();
  conv.messages.append(
      ChatMessage{QStringLiteral("user"), QStringLiteral("t"), { url }});
  CHECK(store.save(conv));
  const Conversation loaded = store.load(conv.id);
  CHECK(loaded.messages.size() == 1);
  CHECK(loaded.messages.at(0).images == QStringList{ url });
  return finishTest("qwen_image_payload_tests");
}
