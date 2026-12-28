#include "textcolor.h"

#include <QTextCursor>

#include "../alerts/alerts.h"
#include "../log/log.h"
#include "../cursor/cursor.h"


void TextColor::setEditor(QTextEdit* editor) {
    m_textEdit = editor;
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

    if (!Cursor::hadSelection(cursor)) {
        cursor.select(QTextCursor::Document);
    }

    QTextCharFormat fmt;
    fmt.setForeground(color);
    cursor.mergeCharFormat(fmt);

    if (Cursor::hadSelection(cursor)) {
        m_textEdit->setTextCursor(cursor);
    } else {
        m_textEdit->mergeCurrentCharFormat(fmt);
    }
}

void TextColor::changeHighligher(const QColor &color) {

    if (!isSetTextEdit() || !color.isValid()) return;

    QTextCursor cursor = m_textEdit->textCursor();


    if (!Cursor::hadSelection(cursor)) {
        cursor.select(QTextCursor::Document);
    }

    QTextCharFormat fmt;
    fmt.setBackground(color);
    cursor.mergeCharFormat(fmt);

    if (Cursor::hadSelection(cursor)) {
        m_textEdit->setTextCursor(cursor);
    } else {
        m_textEdit->mergeCurrentCharFormat(fmt);
    }
}
