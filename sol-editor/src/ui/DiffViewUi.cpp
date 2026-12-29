#include <QHBoxLayout>
#include <QLabel>
#include <QScrollBar>
#include <QSplitter>
#include <QToolButton>
#include <QVBoxLayout>

#include "DiffView.h"
#include "editor/EditorWidget.h"

namespace {
QToolButton* makeBtn(QWidget* parent, const QString& text,
                     const QString& name, bool checkable)
{
    auto* b = new QToolButton(parent);
    b->setObjectName(name);
    b->setProperty("diffBtn", true);
    b->setText(text);
    b->setCheckable(checkable);
    b->setCursor(Qt::PointingHandCursor);
    b->setFocusPolicy(Qt::NoFocus);
    return b;
}
}  // namespace

void DiffView::buildUi()
{
    setObjectName(QStringLiteral("diffView"));
    setAcceptDrops(true);
    setFocusPolicy(Qt::StrongFocus);
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* bar = new QWidget(this);
    bar->setObjectName(QStringLiteral("diffToolbar"));
    auto* barLay = new QHBoxLayout(bar);
    barLay->setContentsMargins(10, 5, 152, 5);
    barLay->setSpacing(6);
    m_title = new QLabel(bar);
    m_title->setObjectName(QStringLiteral("diffTitle"));
    m_badge = new QLabel(bar);
    m_badge->setObjectName(QStringLiteral("diffBadge"));
    barLay->addWidget(m_title);
    barLay->addWidget(m_badge);
    barLay->addStretch(1);
    m_prevBtn = makeBtn(bar, QStringLiteral("▲ 이전"),
                        QStringLiteral("diffPrevBtn"), false);
    m_nextBtn = makeBtn(bar, QStringLiteral("▼ 다음"),
                        QStringLiteral("diffNextBtn"), false);
    m_wsBtn = makeBtn(bar, QStringLiteral("공백 무시"),
                      QStringLiteral("diffWsBtn"), true);
    m_fixedBtn = makeBtn(bar, QStringLiteral("줄 고정"),
                         QStringLiteral("diffFixedBtn"), true);
    m_smartBtn = makeBtn(bar, QStringLiteral("스마트 정렬"),
                         QStringLiteral("diffSmartBtn"), true);
    m_liveBtn = makeBtn(bar, QStringLiteral("실시간"),
                        QStringLiteral("diffLiveBtn"), true);
    m_closeBtn = makeBtn(bar, QStringLiteral("닫기"),
                         QStringLiteral("diffCloseBtn"), false);
    m_fixedBtn->setAutoExclusive(true);
    m_smartBtn->setAutoExclusive(true);
    m_liveBtn->setChecked(true);
    m_smartBtn->setChecked(true);
    barLay->addWidget(m_prevBtn);
    barLay->addWidget(m_nextBtn);
    barLay->addWidget(m_wsBtn);
    barLay->addWidget(m_fixedBtn);
    barLay->addWidget(m_smartBtn);
    barLay->addWidget(m_liveBtn);
    barLay->addWidget(m_closeBtn);
    root->addWidget(bar);

    auto* pathRow = new QWidget(this);
    pathRow->setObjectName(QStringLiteral("diffPathRow"));
    auto* pathLay = new QHBoxLayout(pathRow);
    pathLay->setContentsMargins(10, 4, 10, 4);
    pathLay->setSpacing(10);
    m_leftPathLabel = new QLabel(pathRow);
    m_leftPathLabel->setObjectName(QStringLiteral("diffPathLabel"));
    m_rightPathLabel = new QLabel(pathRow);
    m_rightPathLabel->setObjectName(QStringLiteral("diffPathLabel"));
    m_leftPathLabel->setSizePolicy(QSizePolicy::Ignored,
                                   QSizePolicy::Preferred);
    m_rightPathLabel->setSizePolicy(QSizePolicy::Ignored,
                                    QSizePolicy::Preferred);
    pathLay->addWidget(m_leftPathLabel, 1);
    pathLay->addWidget(m_rightPathLabel, 1);
    root->addWidget(pathRow);

    m_split = new QSplitter(Qt::Horizontal, this);
    m_split->setHandleWidth(2);
    m_left = new EditorWidget(m_split);
    m_right = new EditorWidget(m_split);
    m_left->setObjectName(QStringLiteral("diffLeftPane"));
    m_right->setObjectName(QStringLiteral("diffRightPane"));
    m_left->setReadOnly(true);
    m_right->setReadOnly(true);
    m_split->addWidget(m_left);
    m_split->addWidget(m_right);
    m_split->setSizes({ 600, 600 });
    root->addWidget(m_split, 1);

    connect(m_left->verticalScrollBar(), &QScrollBar::valueChanged, this,
            [this](int v) {
                if (m_syncing) {
                    return;
                }
                syncOtherPane(true, v);
            });
    connect(m_right->verticalScrollBar(), &QScrollBar::valueChanged, this,
            [this](int v) {
                if (m_syncing) {
                    return;
                }
                syncOtherPane(false, v);
            });
    connect(m_prevBtn, &QToolButton::clicked, this,
            [this] { gotoNextDiff(false); });
    connect(m_nextBtn, &QToolButton::clicked, this,
            [this] { gotoNextDiff(true); });
    connect(m_wsBtn, &QToolButton::toggled, this,
            [this](bool on) { setIgnoreWs(on); });
    connect(m_fixedBtn, &QToolButton::clicked, this,
            [this] { setMode(DiffMode::LineFixed); });
    connect(m_smartBtn, &QToolButton::clicked, this,
            [this] { setMode(DiffMode::Smart); });
    connect(m_liveBtn, &QToolButton::toggled, this,
            [this](bool on) { setLiveEnabled(on); });
    connect(m_closeBtn, &QToolButton::clicked, this, &DiffView::closed);
}
