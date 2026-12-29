#pragma once

#include <QFrame>

class QIntValidator;
class QLineEdit;

// Simple "go to line" overlay (Ctrl+G).
class GotoBar : public QFrame {
    Q_OBJECT
public:
    explicit GotoBar(QWidget* parent = nullptr);

    void popup(int currentLine, int maxLine);

signals:
    void lineEntered(int line);
    void closed();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    QLineEdit* m_field = nullptr;
    QIntValidator* m_validator = nullptr;
};
