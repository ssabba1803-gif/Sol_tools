#include "TitleBar.h"

#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QResizeEvent>

#include "TabBar.h"

namespace {
constexpr int kCapsuleReserve = 142;
constexpr int kPathWidth = 210;
}  // namespace

TitleBar::TitleBar(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("titleBar"));
    setFixedHeight(32);
    auto* lay = new QHBoxLayout(this);
    lay->setContentsMargins(4, 0, 4, 0);
    lay->setSpacing(4);

    m_pathLabel = new QLabel(this);
    m_pathLabel->setObjectName(QStringLiteral("pathLabel"));
    m_pathLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_pathLabel->setFixedWidth(kPathWidth);
    lay->addWidget(m_pathLabel, 0);
    auto* reserve = new QWidget(this);
    reserve->setFixedWidth(kCapsuleReserve);
    reserve->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    lay->addWidget(reserve, 0);
}

void TitleBar::addTabBar(TabBar* bar)
{
    auto* lay = static_cast<QHBoxLayout*>(layout());
    lay->insertWidget(0, bar, 1);
}

void TitleBar::setPath(const QString& path, bool dirty)
{
    m_fullPath = path;
    m_dirty = dirty;
    m_pathLabel->setToolTip(path);
    updateElidedPath();
}

QString TitleBar::pathLabelText() const
{
    return m_pathLabel->text();
}

void TitleBar::updateElidedPath()
{
    if (m_fullPath.isEmpty()) {
        m_pathLabel->clear();
        return;
    }
    const QString full = m_fullPath + (m_dirty ? QStringLiteral(" *")
                                               : QString());
    const QFontMetrics fm(m_pathLabel->font());
    m_pathLabel->setText(fm.elidedText(full, Qt::ElideLeft, kPathWidth));
}

void TitleBar::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    updateElidedPath();
}

void TitleBar::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    m_dragging = true;
    m_dragOffset = event->globalPosition().toPoint()
        - window()->frameGeometry().topLeft();
    event->accept();
}

void TitleBar::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_dragging || !(event->buttons() & Qt::LeftButton)) {
        return;
    }
    window()->move(event->globalPosition().toPoint() - m_dragOffset);
    event->accept();
}

void TitleBar::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        emit maximizeRequested();
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}
