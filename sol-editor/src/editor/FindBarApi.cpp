#include "FindBar.h"

#include <QEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QToolButton>

void FindBar::popup(bool withReplace)
{
    setReplaceVisible(withReplace);
    show();
    raise();
    focusSearch();
    emit modeChanged();
}

void FindBar::setSearchText(const QString& text)
{
    m_updating = true;
    m_search->setText(text);
    m_search->selectAll();
    m_updating = false;
}

void FindBar::setReplaceVisible(bool visible)
{
    m_replaceRow->setVisible(visible);
    adjustSize();
}

QString FindBar::searchText() const
{
    return m_search->text();
}

QString FindBar::replaceText() const
{
    return m_replace->text();
}

bool FindBar::caseSensitive() const
{
    return m_case->isChecked();
}

void FindBar::setMatchInfo(int current, int total, bool truncated)
{
    if (total <= 0) {
        m_count->setText(QStringLiteral("0 / 0"));
        showNotice(QString());
        return;
    }
    m_count->setText(QStringLiteral("%1 / %2%3")
                         .arg(current + 1)
                         .arg(total)
                         .arg(truncated ? QStringLiteral("+") : QString()));
    showNotice(truncated
        ? QStringLiteral("일치 50,000개 초과 — 앞 50,000개만 표시")
        : QString());
}

void FindBar::showNotice(const QString& notice)
{
    m_notice->setText(notice);
    m_notice->setVisible(!notice.isEmpty());
    adjustSize();
}

void FindBar::showMessage(const QString& message)
{
    m_count->setText(message);
}

void FindBar::focusSearch()
{
    m_search->setFocus();
    m_search->selectAll();
}

void FindBar::focusReplace()
{
    m_replace->setFocus();
    m_replace->selectAll();
}

void FindBar::emitQuery()
{
    emit queryChanged(m_search->text(), m_case->isChecked());
}

bool FindBar::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() != QEvent::KeyPress) {
        return QFrame::eventFilter(watched, event);
    }
    auto* key = static_cast<QKeyEvent*>(event);
    if (key->key() == Qt::Key_Escape) {
        emit closeRequested();
        return true;
    }
    const bool shift = key->modifiers().testFlag(Qt::ShiftModifier);
    const bool isEnter = key->key() == Qt::Key_Return
        || key->key() == Qt::Key_Enter;
    if (watched == m_search && isEnter && shift) {
        emit prevRequested();
        return true;
    }
    if (watched == m_search && isEnter) {
        emit nextRequested();
        return true;
    }
    if (watched == m_replace && isEnter) {
        emit replaceRequested(m_replace->text());
        return true;
    }
    return QFrame::eventFilter(watched, event);
}
