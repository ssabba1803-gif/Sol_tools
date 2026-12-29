#include "GotoBar.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>

GotoBar::GotoBar(QWidget* parent) : QFrame(parent)
{
    setObjectName(QStringLiteral("gotoBar"));
    setFixedWidth(280);
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(10, 7, 10, 7);
    row->setSpacing(8);
    auto* label = new QLabel(QStringLiteral("줄 이동"), this);
    label->setObjectName(QStringLiteral("countLabel"));
    row->addWidget(label);
    m_field = new QLineEdit(this);
    m_field->setObjectName(QStringLiteral("gotoField"));
    m_field->setPlaceholderText(QStringLiteral("줄 번호 (Enter 이동, Esc 닫기)"));
    m_validator = new QIntValidator(1, 99999999, m_field);
    m_field->setValidator(m_validator);
    m_field->installEventFilter(this);
    row->addWidget(m_field, 1);
    connect(m_field, &QLineEdit::returnPressed, this, [this] {
        const int line = m_field->text().toInt();
        if (line > 0) {
            emit lineEntered(line);
        }
    });
}

void GotoBar::popup(int currentLine, int maxLine)
{
    m_validator->setRange(1, qMax(1, maxLine));
    m_field->setText(QString::number(currentLine));
    show();
    raise();
    m_field->setFocus();
    m_field->selectAll();
}

bool GotoBar::eventFilter(QObject* watched, QEvent* event)
{
    const bool isKey = event->type() == QEvent::KeyPress;
    const bool isField = watched == m_field;
    if (isKey && isField
        && static_cast<QKeyEvent*>(event)->key() == Qt::Key_Escape) {
        emit closed();
        return true;
    }
    return QFrame::eventFilter(watched, event);
}
