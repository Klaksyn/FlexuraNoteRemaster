#pragma once

#include <QTextEdit>
#include <QColor>

class TextColor {

public:
    void setEditor(QTextEdit* editor);

    void changeColor(const QColor& color);
    void changeHighligher(const QColor& color);

private:
    bool isSetTextEdit();
    bool hadSelection();

    QTextEdit* m_textEdit = nullptr;
};
