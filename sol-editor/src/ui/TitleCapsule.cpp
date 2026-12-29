#include "TitleCapsule.h"

#include <QHBoxLayout>
#include <QToolButton>

namespace {
QToolButton* makeCapsuleBtn(QWidget* parent, const QString& text,
                            const QString& name, const QString& tip)
{
    auto* b = new QToolButton(parent);
    b->setObjectName(name);
    b->setText(text);
    b->setToolTip(tip);
    b->setFixedSize(26, 24);
    b->setCursor(Qt::PointingHandCursor);
    b->setFocusPolicy(Qt::NoFocus);
    return b;
}
}  // namespace

TitleCapsule::TitleCapsule(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("titleCapsule"));
    setAttribute(Qt::WA_StyledBackground, true);
    auto* lay = new QHBoxLayout(this);
    lay->setContentsMargins(5, 2, 5, 2);
    lay->setSpacing(1);
    m_menuBtn = makeCapsuleBtn(this, QStringLiteral("≡"),
                               QStringLiteral("menuBtn"),
                               QStringLiteral("메뉴 (파일·설정·도움말)"));
    QToolButton* minBtn = makeCapsuleBtn(this, QStringLiteral("─"),
                                         QStringLiteral("winBtn"),
                                         QStringLiteral("최소화"));
    QToolButton* maxBtn = makeCapsuleBtn(this, QStringLiteral("□"),
                                         QStringLiteral("winBtn"),
                                         QStringLiteral("최대화"));
    QToolButton* closeBtn = makeCapsuleBtn(this, QStringLiteral("×"),
                                           QStringLiteral("winClose"),
                                           QStringLiteral("닫기"));
    lay->addWidget(m_menuBtn);
    lay->addWidget(minBtn);
    lay->addWidget(maxBtn);
    lay->addWidget(closeBtn);
    connect(m_menuBtn, &QToolButton::clicked, this,
            &TitleCapsule::menuRequested);
    connect(minBtn, &QToolButton::clicked, this,
            &TitleCapsule::minimizeRequested);
    connect(maxBtn, &QToolButton::clicked, this,
            &TitleCapsule::maximizeRequested);
    connect(closeBtn, &QToolButton::clicked, this,
            &TitleCapsule::closeRequested);
}
