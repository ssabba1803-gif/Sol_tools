#pragma once

#include <QFrame>

class CodeBlock : public QFrame {
  Q_OBJECT
 public:
  CodeBlock(const QString& code, const QString& lang, int fontPx = 12,
            QWidget* parent = nullptr);
  void setFontPx(int px);

 private:
  void render();
  QString m_code;
  QString m_lang;
  int m_fontPx = 12;
  class QLabel* m_body = nullptr;
};
