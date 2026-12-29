#include "ui/CleanupDialog.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "core/TextUtil.h"

CleanupDialog::CleanupDialog(QWidget* parent) : QDialog(parent) {
  setObjectName(QStringLiteral("cleanupDialog"));
  setWindowTitle(QStringLiteral("월요 정리 브리핑"));
  setModal(false);
  resize(680, 520);
  auto* outer = new QVBoxLayout(this);
  outer->setContentsMargins(16, 14, 16, 14);
  outer->setSpacing(10);
  auto* head = new QHBoxLayout();
  auto* title = new QLabel(QStringLiteral("🧹 월요 정리 브리핑"), this);
  title->setObjectName(QStringLiteral("drawerTitle"));
  head->addWidget(title);
  head->addStretch(1);
  auto* closeBtn = new QPushButton(QStringLiteral("닫기"), this);
  closeBtn->setObjectName(QStringLiteral("secondaryBtn"));
  closeBtn->setCursor(Qt::PointingHandCursor);
  head->addWidget(closeBtn);
  outer->addLayout(head);
  m_summary = new QLabel(QStringLiteral(""), this);
  m_summary->setObjectName(QStringLiteral("fieldHint"));
  m_summary->setWordWrap(true);
  outer->addWidget(m_summary);
  auto* scroll = new QScrollArea(this);
  scroll->setWidgetResizable(true);
  scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  auto* host = new QWidget(scroll);
  host->setObjectName(QStringLiteral("drawerPage"));
  m_listLayout = new QVBoxLayout(host);
  m_listLayout->setContentsMargins(0, 0, 4, 0);
  m_listLayout->setSpacing(8);
  m_listLayout->addStretch(1);
  scroll->setWidget(host);
  outer->addWidget(scroll, 1);
  connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
}

void CleanupDialog::clearCards() {
  while (m_listLayout->count() > 0) {
    QLayoutItem* it = m_listLayout->takeAt(0);
    if (it->widget()) {
      it->widget()->deleteLater();
    }
    delete it;
  }
  m_listLayout->addStretch(1);
  m_cards.clear();
}

void CleanupDialog::setCandidates(const QVector<CleanupCandidate>& cands) {
  clearCards();
  qint64 total = 0;
  int compressCount = 0;
  for (const CleanupCandidate& c : cands) {
    total += c.bytes;
    if (c.action == QStringLiteral("compress")) {
      ++compressCount;
    }
  }
  m_summary->setText(
      QStringLiteral("후보 %1건 · 예상 절약 %2 · 허락한 항목만 압축/삭제합니다. "
                     "자동 삭제는 없습니다.")
          .arg(cands.size())
          .arg(textutil::humanSize(total)));
  for (const CleanupCandidate& c : cands) {
    auto* card = new QFrame();
    card->setObjectName(QStringLiteral("candidateCard"));
    auto* h = new QHBoxLayout(card);
    h->setContentsMargins(12, 9, 10, 9);
    h->setSpacing(8);
    auto* col = new QVBoxLayout();
    col->setSpacing(2);
    auto* t = new QLabel(c.title, card);
    t->setObjectName(QStringLiteral("candTitle"));
    t->setWordWrap(true);
    col->addWidget(t);
    auto* d = new QLabel(QStringLiteral("%1 · %2")
                             .arg(c.detail, textutil::humanSize(c.bytes)),
                         card);
    d->setObjectName(QStringLiteral("candDetail"));
    d->setWordWrap(true);
    col->addWidget(d);
    h->addLayout(col, 1);
    const bool compress = c.action == QStringLiteral("compress");
    auto* act = new QPushButton(
        compress ? QStringLiteral("압축") : QStringLiteral("삭제"), card);
    act->setObjectName(compress ? QStringLiteral("secondaryBtn")
                                : QStringLiteral("dangerBtn"));
    act->setCursor(Qt::PointingHandCursor);
    h->addWidget(act);
    auto* skip = new QPushButton(QStringLiteral("무시"), card);
    skip->setObjectName(QStringLiteral("secondaryBtn"));
    skip->setCursor(Qt::PointingHandCursor);
    h->addWidget(skip);
    const qint64 id = c.id;
    const QString title = c.title;
    // Confirm the exact item and action before touching mails/attachments.
    connect(act, &QPushButton::clicked, this,
            [this, id, title, compress]() {
              const auto ans = QMessageBox::question(
                  this, QStringLiteral("정리 확인"),
                  QStringLiteral("‘%1’ 항목을 %2할까요?")
                      .arg(title, compress ? QStringLiteral("압축")
                                           : QStringLiteral("삭제")),
                  QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
              if (ans == QMessageBox::Yes) {
                emit applyRequested(id);
              }
            });
    connect(skip, &QPushButton::clicked, this,
            [this, id]() { emit dismissRequested(id); });
    m_listLayout->insertWidget(m_listLayout->count() - 1, card);
    m_cards.append(card);
    Q_UNUSED(compressCount);
  }
  if (cands.isEmpty()) {
    auto* none = new QLabel(QStringLiteral("정리할 후보가 없습니다."));
    none->setObjectName(QStringLiteral("fieldHint"));
    m_listLayout->insertWidget(0, none);
    m_cards.append(none);
  }
}
