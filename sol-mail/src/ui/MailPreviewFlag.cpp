#include <QPushButton>

#include "ui/MailPreview.h"

void MailPreview::updateFlagUi() {
  if (!m_flagBtn) {
    return;
  }
  const bool on = m_detail.row.id > 0 && m_detail.row.flagged;
  m_flagBtn->setChecked(on);
  m_flagBtn->setText(on ? QStringLiteral("★ 고정됨")
                        : QStringLiteral("☆ 고정"));
}

void MailPreview::setFlagged(bool flagged) {
  m_detail.row.flagged = flagged;
  updateFlagUi();
}

void MailPreview::onFlagClicked() {
  if (m_detail.row.id <= 0) {
    updateFlagUi();
    return;
  }
  emit flagToggleRequested(m_detail.row.id, !m_detail.row.flagged);
}
