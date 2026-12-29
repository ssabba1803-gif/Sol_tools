#include <QPushButton>
#include <QScrollBar>

#include "core/HtmlDark.h"
#include "core/HtmlImageFilter.h"
#include "core/TextUtil.h"
#include "ui/AttachmentPanel.h"
#include "ui/MailPreview.h"
#include "ui/MailTextBrowser.h"

void MailPreview::setRemoteImages(const QHash<QString, QImage>& images) {
  m_remote = images;
  if (m_allowExternal) {
    render();
  }
}

void MailPreview::allowExternalImages() {
  m_allowExternal = true;
  m_blockedCount = 0;
  m_imageBtn->hide();
  render();
}

void MailPreview::render() {
  if (m_detail.row.id <= 0) {
    return;
  }
  const QString html = m_detail.bodyHtml.trimmed().isEmpty()
                           ? textutil::plainToHtml(m_detail.bodyText)
                           : m_detail.bodyHtml;
  const ImageFilterResult fr = filterHtmlImages(
      m_cidFiles, html, m_allowExternal,
      QString::number(m_detail.row.id));
  m_blockedCount = fr.blockedExternal;
  m_blockedUrls = fr.externalUrls;
  if (m_allowExternal) {
    m_blockedUrls.clear();
  }
  const QString finalHtml =
      m_dark ? htmldark::toDarkHtml(fr.html) : htmldark::toLightHtml(fr.html);
  m_browser->setCidFiles(m_cidFiles);
  m_browser->setRemoteImages(m_remote);
  m_browser->setHtml(finalHtml);
  if (m_browser->verticalScrollBar()) {
    m_browser->verticalScrollBar()->setValue(0);
  }
  const bool showImgBtn = m_blockedCount > 0 && !m_allowExternal;
  m_imageBtn->setVisible(showImgBtn);
  m_imageBtn->setText(
      QStringLiteral("🖼 이미지 표시 (%1)").arg(m_blockedCount));
}
