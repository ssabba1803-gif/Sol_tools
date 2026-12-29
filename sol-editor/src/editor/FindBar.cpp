#include "FindBar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

FindBar::FindBar(QWidget* parent) : QFrame(parent)
{
    setObjectName(QStringLiteral("findBar"));
    setFixedWidth(408);
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 7, 8, 7);
    root->setSpacing(5);

    auto* row = new QHBoxLayout();
    row->setSpacing(4);
    m_search = new QLineEdit(this);
    m_search->setObjectName(QStringLiteral("findField"));
    m_search->setPlaceholderText(QStringLiteral("찾기"));
    m_search->installEventFilter(this);
    row->addWidget(m_search, 1);

    m_count = new QLabel(QStringLiteral("0 / 0"), this);
    m_count->setObjectName(QStringLiteral("countLabel"));
    m_count->setMinimumWidth(52);
    m_count->setAlignment(Qt::AlignCenter);
    row->addWidget(m_count);

    auto makeBtn = [this, row](const QString& text, const QString& tip,
                               bool checkable) {
        auto* b = new QToolButton(this);
        b->setObjectName(QStringLiteral("findBtn"));
        b->setText(text);
        b->setToolTip(tip);
        b->setCheckable(checkable);
        b->setCursor(Qt::PointingHandCursor);
        b->setFocusPolicy(Qt::NoFocus);
        row->addWidget(b);
        return b;
    };
    m_case = makeBtn(QStringLiteral("Aa"),
                     QStringLiteral("대소문자 구분"), true);
    m_prev = makeBtn(QStringLiteral("▲"),
                     QStringLiteral("이전 일치 (Shift+Enter)"), false);
    m_next = makeBtn(QStringLiteral("▼"),
                     QStringLiteral("다음 일치 (Enter)"), false);
    m_close = makeBtn(QStringLiteral("✕"),
                      QStringLiteral("닫기 (Esc)"), false);
    root->addLayout(row);

    m_replaceRow = new QWidget(this);
    auto* rrow = new QHBoxLayout(m_replaceRow);
    rrow->setContentsMargins(0, 0, 0, 0);
    rrow->setSpacing(4);
    m_replace = new QLineEdit(m_replaceRow);
    m_replace->setObjectName(QStringLiteral("replaceField"));
    m_replace->setPlaceholderText(QStringLiteral("바꾸기"));
    m_replace->installEventFilter(this);
    rrow->addWidget(m_replace, 1);
    auto makeAction = [this, rrow](const QString& text) {
        auto* b = new QPushButton(text, this);
        b->setObjectName(QStringLiteral("findAction"));
        b->setCursor(Qt::PointingHandCursor);
        b->setFocusPolicy(Qt::NoFocus);
        rrow->addWidget(b);
        return b;
    };
    QPushButton* replaceBtn = makeAction(QStringLiteral("바꾸기"));
    QPushButton* replaceAllBtn = makeAction(QStringLiteral("모두 바꾸기"));
    root->addWidget(m_replaceRow);
    m_replaceRow->hide();

    m_notice = new QLabel(this);
    m_notice->setObjectName(QStringLiteral("countLabel"));
    m_notice->setWordWrap(true);
    m_notice->hide();
    root->addWidget(m_notice);

    connect(m_search, &QLineEdit::textChanged, this, [this] {
        if (!m_updating) {
            emitQuery();
        }
    });
    connect(m_case, &QToolButton::toggled, this, [this] {
        if (!m_updating) {
            emitQuery();
        }
    });
    connect(m_next, &QToolButton::clicked, this, &FindBar::nextRequested);
    connect(m_prev, &QToolButton::clicked, this, &FindBar::prevRequested);
    connect(m_close, &QToolButton::clicked, this, &FindBar::closeRequested);
    connect(replaceBtn, &QPushButton::clicked, this,
            [this] { emit replaceRequested(m_replace->text()); });
    connect(replaceAllBtn, &QPushButton::clicked, this,
            [this] { emit replaceAllRequested(m_replace->text()); });
}
