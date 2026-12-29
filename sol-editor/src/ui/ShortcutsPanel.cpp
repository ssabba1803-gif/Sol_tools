#include "ShortcutsPanel.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

ShortcutsPanel::ShortcutsPanel(QWidget* parent) : QFrame(parent)
{
    setObjectName(QStringLiteral("shortcutsPanel"));
    setFocusPolicy(Qt::StrongFocus);
    setFixedWidth(440);
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 14, 16, 14);
    root->setSpacing(8);

    auto* title = new QLabel(QStringLiteral("단축키"), this);
    title->setObjectName(QStringLiteral("panelTitle"));
    root->addWidget(title);

    m_hint = new QLabel(
        QStringLiteral("행을 클릭한 뒤 원하는 키를 누르세요. Esc 닫기"), this);
    m_hint->setObjectName(QStringLiteral("panelHint"));
    root->addWidget(m_hint);

    m_list = new QTreeWidget(this);
    m_list->setObjectName(QStringLiteral("shortcutList"));
    m_list->setColumnCount(2);
    m_list->setHeaderLabels({ QStringLiteral("동작"),
                              QStringLiteral("단축키") });
    m_list->setRootIsDecorated(false);
    m_list->setUniformRowHeights(true);
    m_list->setFocusPolicy(Qt::NoFocus);
    m_list->setSelectionMode(QAbstractItemView::SingleSelection);
    m_list->header()->setStretchLastSection(true);
    m_list->setColumnWidth(0, 250);
    m_list->setFixedHeight(388);
    root->addWidget(m_list);

    m_warn = new QLabel(this);
    m_warn->setObjectName(QStringLiteral("panelWarn"));
    m_warn->setWordWrap(true);
    m_warn->setMinimumHeight(18);
    root->addWidget(m_warn);

    auto* buttons = new QHBoxLayout();
    buttons->setSpacing(8);
    m_reset = new QPushButton(QStringLiteral("기본값 복원"), this);
    m_reset->setObjectName(QStringLiteral("panelBtn"));
    m_reset->setFocusPolicy(Qt::NoFocus);
    m_reset->setCursor(Qt::PointingHandCursor);
    m_close = new QPushButton(QStringLiteral("닫기 (Esc)"), this);
    m_close->setObjectName(QStringLiteral("panelBtn"));
    m_close->setFocusPolicy(Qt::NoFocus);
    m_close->setCursor(Qt::PointingHandCursor);
    buttons->addWidget(m_reset);
    buttons->addStretch(1);
    buttons->addWidget(m_close);
    root->addLayout(buttons);

    connect(m_list, &QTreeWidget::itemClicked, this,
            [this](QTreeWidgetItem* item, int) {
                if (item) {
                    onRowClicked(m_list->indexOfTopLevelItem(item), 0);
                }
            });
    connect(m_reset, &QPushButton::clicked, this,
            &ShortcutsPanel::onResetClicked);
    connect(m_close, &QPushButton::clicked, this,
            &ShortcutsPanel::closePanel);
}
