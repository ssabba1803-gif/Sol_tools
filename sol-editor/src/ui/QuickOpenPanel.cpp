#include "QuickOpenPanel.h"

#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QVBoxLayout>

#include "core/QuickOpenService.h"

QuickOpenPanel::QuickOpenPanel(QWidget* parent) : QFrame(parent)
{
    buildUi();
    m_service = new QuickOpenService(this);
    connect(m_service, &QuickOpenService::scanned, this,
            &QuickOpenPanel::onScanned);
    connect(m_field, &QLineEdit::textChanged, this,
            [this](const QString& text) { applyFilter(text); });
    connect(m_field, &QLineEdit::returnPressed, this,
            &QuickOpenPanel::onActivated);
    connect(m_list, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem*) { onItemDoubleClicked(); });
    m_field->installEventFilter(this);
    hide();
}

void QuickOpenPanel::buildUi()
{
    setObjectName(QStringLiteral("quickOpenPanel"));
    setFixedWidth(640);
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(12, 10, 12, 12);
    root->setSpacing(6);
    m_field = new QLineEdit(this);
    m_field->setObjectName(QStringLiteral("quickOpenField"));
    m_field->setPlaceholderText(
        QStringLiteral("파일 이름 입력 (부분 일치 · Ctrl+P)"));
    root->addWidget(m_field);
    m_hint = new QLabel(this);
    m_hint->setObjectName(QStringLiteral("panelHint"));
    root->addWidget(m_hint);
    m_list = new QListWidget(this);
    m_list->setObjectName(QStringLiteral("quickList"));
    m_list->setUniformItemSizes(true);
    m_list->setMinimumHeight(180);
    m_list->setMaximumHeight(320);
    m_list->setFocusPolicy(Qt::NoFocus);
    root->addWidget(m_list);
}

void QuickOpenPanel::open(const QString& root)
{
    m_root = root;
    centerOnParent();
    show();
    raise();
    m_field->setFocus();
    const QSignalBlocker block(m_field);
    m_field->clear();
    const bool cached = m_cachedRoot == root && !m_files.isEmpty();
    if (cached) {
        m_scanning = false;
        applyFilter(QString());
        return;
    }
    m_files.clear();
    m_list->clear();
    m_scanning = true;
    m_hint->setText(QStringLiteral("파일 목록 준비 중…"));
    m_service->scan(root);
}

void QuickOpenPanel::closePanel()
{
    if (!isVisible()) {
        return;
    }
    hide();
    emit closed();
}

void QuickOpenPanel::centerOnParent()
{
    QWidget* p = parentWidget();
    if (!p) {
        return;
    }
    adjustSize();
    const int x = qMax(0, (p->width() - width()) / 2);
    move(x, 56);
}

bool QuickOpenPanel::eventFilter(QObject* watched, QEvent* event)
{
    const bool mine = watched == m_field && event->type() == QEvent::KeyPress;
    if (!mine) {
        return QFrame::eventFilter(watched, event);
    }
    auto* ke = static_cast<QKeyEvent*>(event);
    const int k = ke->key();
    if (k == Qt::Key_Escape) {
        closePanel();
        return true;
    }
    if (k == Qt::Key_Return || k == Qt::Key_Enter) {
        onActivated();
        return true;
    }
    if (k == Qt::Key_Down) {
        moveSelection(1);
        return true;
    }
    if (k == Qt::Key_Up) {
        moveSelection(-1);
        return true;
    }
    return QFrame::eventFilter(watched, event);
}

void QuickOpenPanel::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape) {
        closePanel();
        event->accept();
        return;
    }
    QFrame::keyPressEvent(event);
}
