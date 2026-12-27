#include "textcolor.h"

#include <QTextCursor>

#include "../alerts/alerts.h"
#include "../log/log.h"


void TextColor::setEditor(QTextEdit* editor) {
    m_textEdit = editor;
}

bool TextColor::hadSelection() {
    QTextCursor cursor = m_textEdit->textCursor();
    return cursor.hasSelection();
}

bool TextColor::isSetTextEdit() {
    if (!m_textEdit) {
        Alerts::critical("Text Color", "text edit = nullptr. You need to set textEdit!");
        Log::error("TextFormatter::TextFormatter(parent) was not called before using TextFormatter!");
        return false;
    }

    return true;
}

void TextColor::changeColor(const QColor& color) {
    if (!isSetTextEdit() || !color.isValid()) return;

    QTextCursor cursor = m_textEdit->textCursor();


    if (!hadSelection()) {
        cursor.select(QTextCursor::Document);
    }

    QTextCharFormat fmt;
    fmt.setForeground(color);
    cursor.mergeCharFormat(fmt);

    if (hadSelection()) {
        m_textEdit->setTextCursor(cursor);
    } else {
        m_textEdit->mergeCurrentCharFormat(fmt);
    }


}
