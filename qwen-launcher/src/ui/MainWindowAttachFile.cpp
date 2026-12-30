#include "ui/MainWindow.h"

#include <QFile>
#include <QFileInfo>
#include <QImage>

#include "core/ImagePayload.h"
#include "core/SmartExcerpt.h"
#include "core/TextDecode.h"
#include "ui/ChatView.h"
#include "ui/ImagePayloadUi.h"
#include "ui/InputBar.h"

namespace {

QString excerptErrorText(const QString& path, const QString& err) {
  if (!err.isEmpty()) {
    return err;
  }
  return QStringLiteral("파일을 읽을 수 없습니다: %1").arg(path);
}

bool hasImageExt(const QString& path) {
  const QString e = QFileInfo(path).suffix().toLower();
  return e == QLatin1String("png") || e == QLatin1String("jpg") ||
         e == QLatin1String("jpeg") || e == QLatin1String("webp") ||
         e == QLatin1String("bmp");
}

}  // namespace

void MainWindow::wireImagePaste() {
  connect(m_input, &InputBar::imagePasted, this,
          [this](const QImage& img) { addImagePending(img, QString()); });
}

void MainWindow::addImagePending(const QImage& img, const QString& name) {
  if (img.isNull()) {
    m_chat->addNotice(QStringLiteral("이미지를 읽을 수 없습니다."));
    return;
  }
  int count = 0;
  for (const PendingContext& p : m_pending) {
    count += imagex::isImagePending(p.text, nullptr) ? 1 : 0;
  }
  if (count >= imagex::kMaxImages) {
    m_chat->addNotice(QStringLiteral("이미지는 최대 %1장까지 첨부할 수 있습니다.")
                          .arg(imagex::kMaxImages));
    return;
  }
  const QByteArray png = imagex::encodeForChat(img);
  if (png.isEmpty()) {
    m_chat->addNotice(QStringLiteral(
        "이미지를 변환할 수 없습니다 (손상되었거나 너무 큽니다)."));
    return;
  }
  const QString label = name.isEmpty()
                            ? imagex::chipLabel(count + 1, png.size())
                            : imagex::fileChipLabel(name, png.size());
  addPending(label, imagex::pendingMarker(imagex::dataUrl(png)));
  updateActivity();
}

void MainWindow::attachExcerptFile(const QFileInfo& fi) {
  const QString path = fi.absoluteFilePath();
  QString err;
  const SmartExcerpt ex = attachx::excerptFile(path, &err);
  if (!ex.ok) {
    m_chat->addNotice(excerptErrorText(path, err));
    return;
  }
  addPending(attachx::chipLabel(fi.fileName(), fi.size(), true), ex.text);
  updateActivity();
}

// Plain text attachment: files up to 50MB are accepted. Above 12KB the
// content becomes a smart excerpt (6,000B head + error lines + 6,000B tail)
// and the chip says "(원본 X MB · 핵심 구간 발췌)". Image files go through
// the base64 image_url path, never text decoding.
void MainWindow::attachPlainFile(const QFileInfo& fi) {
  const QString path = fi.absoluteFilePath();
  if (hasImageExt(path)) {
    addImagePending(imagex::loadImageFile(path), fi.fileName());
    return;
  }
  if (fi.size() > attachx::kMaxFileBytes) {
    m_chat->addNotice(QStringLiteral(
        "파일이 50MB를 넘어 첨부할 수 없습니다: %1")
                          .arg(fi.fileName()));
    return;
  }
  if (fi.size() > attachx::kInlineBytes) {
    attachExcerptFile(fi);
    return;
  }
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) {
    m_chat->addNotice(excerptErrorText(path, QString()));
    return;
  }
  const QByteArray head = f.read(attachx::kInlineBytes);
  if (textx::looksBinary(head)) {
    m_chat->addNotice(QStringLiteral(
        "바이너리(텍스트 아님) 파일은 텍스트로 첨부할 수 없습니다: %1")
                          .arg(fi.fileName()));
    return;
  }
  const QString text = textx::decodeBytes(head);
  addPending(attachx::chipLabel(fi.fileName(), fi.size(), false), text);
}
