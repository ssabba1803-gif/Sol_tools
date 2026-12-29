#pragma once

#include <QWidget>

class QToolButton;

// Floating translucent top-right capsule overlay: [ ≡ ] [ ─ ] [ □ ] [ × ]
// The ≡ button opens a single unified menu of every action/setting.
class TitleCapsule : public QWidget {
    Q_OBJECT
public:
    explicit TitleCapsule(QWidget* parent = nullptr);
    QToolButton* menuButton() const { return m_menuBtn; }

signals:
    void menuRequested();
    void minimizeRequested();
    void maximizeRequested();
    void closeRequested();

private:
    QToolButton* m_menuBtn = nullptr;
};
