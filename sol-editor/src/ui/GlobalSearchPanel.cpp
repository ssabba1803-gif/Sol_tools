#include "GlobalSearchPanel.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>

GlobalSearchPanel::GlobalSearchPanel(QWidget* parent) : QFrame(parent)
{
    setObjectName(QStringLiteral("searchPanel"));
    setFixedWidth(580);
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(12, 10, 12, 12);
    root->setSpacing(6);

    auto* top = new QHBoxLayout();
    top->setSpacing(6);
    m_title = new QLabel(QStringLiteral("폴더 전체 찾기"), this);
    m_title->setObjectName(QStringLiteral("panelTitle"));
    top->addWidget(m_title);
    top->addStretch(1);
    m_closeBtn = new QToolButton(this);
    m_closeBtn->setObjectName(QStringLiteral("panelCloseBtn"));
    m_closeBtn->setText(QStringLiteral("✕"));
    m_closeBtn->setToolTip(QStringLiteral("닫기 (Esc)"));
    m_closeBtn->setCursor(Qt::PointingHandCursor);
    m_closeBtn->setFocusPolicy(Qt::NoFocus);
    top->addWidget(m_closeBtn);
    root->addLayout(top);

    m_rootLabel = new QLabel(this);
    m_rootLabel->setObjectName(QStringLiteral("panelHint"));
    root->addWidget(m_rootLabel);

    auto* findRow = new QHBoxLayout();
    findRow->setSpacing(6);
    m_search = new QLineEdit(this);
    m_search->setObjectName(QStringLiteral("globalFindField"));
    m_search->setPlaceholderText(QStringLiteral("찾을 내용"));
    findRow->addWidget(m_search, 1);
    m_case = new QCheckBox(QStringLiteral("Aa"), this);
    m_case->setToolTip(QStringLiteral("대소문자 구분"));
    findRow->addWidget(m_case);
    root->addLayout(findRow);

    auto* replRow = new QHBoxLayout();
    replRow->setSpacing(6);
    m_replace = new QLineEdit(this);
    m_replace->setObjectName(QStringLiteral("globalReplaceField"));
    m_replace->setPlaceholderText(QStringLiteral("바꿀 내용"));
    replRow->addWidget(m_replace, 1);
    m_replaceBtn = new QPushButton(QStringLiteral("선택 바꾸기"), this);
    m_replaceBtn->setObjectName(QStringLiteral("panelBtn"));
    m_replaceBtn->setCursor(Qt::PointingHandCursor);
    m_replaceBtn->setFocusPolicy(Qt::NoFocus);
    replRow->addWidget(m_replaceBtn);
    root->addLayout(replRow);
    m_replace->hide();
    m_replaceBtn->hide();

    m_status = new QLabel(this);
    m_status->setObjectName(QStringLiteral("panelHint"));
    m_status->setWordWrap(true);
    root->addWidget(m_status);

    m_tree = new QTreeWidget(this);
    m_tree->setObjectName(QStringLiteral("searchTree"));
    m_tree->setColumnCount(2);
    m_tree->setHeaderLabels({ QStringLiteral("파일 / 일치 위치"),
                              QStringLiteral("일치") });
    m_tree->setUniformRowHeights(true);
    m_tree->header()->setStretchLastSection(false);
    m_tree->setColumnWidth(0, 470);
    m_tree->setColumnWidth(1, 70);
    m_tree->setMinimumHeight(170);
    m_tree->setMaximumHeight(320);
    root->addWidget(m_tree);

    m_debounce = new QTimer(this);
    m_debounce->setSingleShot(true);
    m_service = new FolderSearchService(this);
    connect(m_debounce, &QTimer::timeout, this,
            [this] { startSearch(); });
    connect(m_service, &FolderSearchService::found, this,
            &GlobalSearchPanel::onFound);
    connect(m_search, &QLineEdit::textChanged, this,
            [this] { onQueryChanged(); });
    connect(m_case, &QCheckBox::toggled, this, [this] { onQueryChanged(); });
    connect(m_tree, &QTreeWidget::itemClicked, this,
            &GlobalSearchPanel::onItemClicked);
    connect(m_replaceBtn, &QPushButton::clicked, this,
            &GlobalSearchPanel::onReplaceClicked);
    connect(m_closeBtn, &QToolButton::clicked, this,
            &GlobalSearchPanel::onCloseClicked);
    hide();
}

QString GlobalSearchPanel::needle() const
{
    return m_search->text();
}

QString GlobalSearchPanel::replacement() const
{
    return m_replace->text();
}

bool GlobalSearchPanel::caseSensitive() const
{
    return m_case->isChecked();
}
