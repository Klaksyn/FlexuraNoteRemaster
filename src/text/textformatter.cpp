#include "textformatter.h"
#include "../log/log.h"
#include "../alerts/alerts.h"

#include <QString>
#include <QFont>
#include <QTextCursor>
#include <QTextEdit>
#include <QLineEdit>
#include <QRegularExpression>
#include <QObject>


TextFormatter::TextFormatter() = default;

void TextFormatter::setEditor(QTextEdit* editor) {
    m_textEdit = editor;
}

bool TextFormatter::isTextEditSet() {
    if (m_textEdit == nullptr) {
        Log::error("TextFormatter::TextFormatter(parent) was not called before using TextFormatter!");
        return false;
    }

    return true;
}


//==================================================
//                      Zoom
//==================================================
int TextFormatter::getCurrentZoomValue() {
    if (!isTextEditSet()) return 0;

    return m_textEdit->font().pointSize();
}

void TextFormatter::setPointSizeZoom(int size) {
    if (!isTextEditSet()) return;

    QFont font = m_textEdit->font();
    font.setPointSize(qBound(MIN_ZOOM, size, MAX_ZOOM));
    m_textEdit->setFont(font);
}

void TextFormatter::zoomIn(int range) {
    if (!isTextEditSet()) return;

    int currentSize = getCurrentZoomValue();
    if (currentSize <= 0) return;

    m_textEdit->zoomIn(range);
}

void TextFormatter::zoomOut(int range) {
    if (!isTextEditSet()) return;

    int currentSize = getCurrentZoomValue();
    if (currentSize <= 0) return;

    m_textEdit->zoomOut(range);

}

void TextFormatter::zoomReset() {
    setPointSizeZoom(DEFAULT_ZOOM);
}

//==================================================
//                      Styles
//==================================================
void TextFormatter::toggleBold() {
    if (!isTextEditSet()) return;

    QTextCursor cursor = m_textEdit->textCursor();
    QTextCharFormat fmt;

    bool isBold = (cursor.charFormat().fontWeight() == QFont::Bold);
    fmt.setFontWeight(isBold ? QFont::Normal : QFont::Bold);

    cursor.mergeCharFormat(fmt);
    m_textEdit->mergeCurrentCharFormat(fmt);
}

void TextFormatter::toggleItalic() {
    if (!isTextEditSet()) return;

    QTextCursor cursor = m_textEdit->textCursor();
    QTextCharFormat fmt;

    fmt.setFontItalic(!cursor.charFormat().fontItalic());

    cursor.mergeCharFormat(fmt);
    m_textEdit->mergeCurrentCharFormat(fmt);
}

void TextFormatter::toggleUnderline() {
    if (!isTextEditSet()) return;

    QTextCursor cursor = m_textEdit->textCursor();
    QTextCharFormat fmt;

    fmt.setFontUnderline(!cursor.charFormat().fontUnderline());

    cursor.mergeCharFormat(fmt);
    m_textEdit->mergeCurrentCharFormat(fmt);
}

void TextFormatter::toggleStrikeOut() {
    if (!isTextEditSet()) return;

    QTextCursor cursor = m_textEdit->textCursor();
    QTextCharFormat fmt;

    fmt.setFontStrikeOut(!cursor.charFormat().fontStrikeOut());

    cursor.mergeCharFormat(fmt);
    m_textEdit->mergeCurrentCharFormat(fmt);
}

bool TextFormatter::isBold(QTextCharFormat fmt) {
    return fmt.fontWeight() >= QFont::Bold;
}

bool TextFormatter::isItalic(QTextCharFormat fmt) {
    return fmt.fontItalic();
}

bool TextFormatter::isUnderline(QTextCharFormat fmt) {
    return fmt.fontUnderline();
}

bool TextFormatter::isStrikeOut(QTextCharFormat fmt) {
    return fmt.fontStrikeOut();
}

void TextFormatter::alignRight() {
    QTextCursor cursor = m_textEdit->textCursor();
    QTextBlockFormat blockFormat = cursor.blockFormat();

    blockFormat.setAlignment(Qt::AlignRight);
    cursor.setBlockFormat(blockFormat);
    m_textEdit->setTextCursor(cursor);
}

void TextFormatter::alignLeft() {
    QTextCursor cursor = m_textEdit->textCursor();
    QTextBlockFormat blockFormat = cursor.blockFormat();

    blockFormat.setAlignment(Qt::AlignLeft);
    cursor.setBlockFormat(blockFormat);
    m_textEdit->setTextCursor(cursor);
}

void TextFormatter::alignCenter() {
    QTextCursor cursor = m_textEdit->textCursor();
    QTextBlockFormat blockFormat = cursor.blockFormat();

    blockFormat.setAlignment(Qt::AlignCenter);
    cursor.setBlockFormat(blockFormat);
    m_textEdit->setTextCursor(cursor);
}

