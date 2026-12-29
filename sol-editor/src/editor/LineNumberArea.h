#pragma once

#include <QWidget>

class EditorWidget;

class LineNumberArea : public QWidget {
public:
    explicit LineNumberArea(EditorWidget* editor);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    EditorWidget* m_editor;
};
