#include "textformatter.h"
#include "../log/log.h"
#include "../alerts/alerts.h"

#include <QString>
#include <QFont>
#include <QFontDialog>
#include <QTextCursor>
#include <QTextEdit>
#include <QLineEdit>
#include <QRegularExpression>

TextFormatter::TextFormatter() = default;

void TextFormatter::setEditor(QTextEdit* editor) {
    m_textEdit = editor;
}


bool TextFormatter::isTextSelected() {
    return m_textEdit->textCursor().hasSelection();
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
    if (!isTextEditSet()) return -1;

    int size = m_textEdit->font().pointSize();

    if (size <= 0) {
        // If the font is specified in pixels, we take the actual size in points
        size = m_textEdit->fontInfo().pointSize();
    }

    return size;
}

int TextFormatter::stepForZoom(int range) {
    if (!isTextEditSet()) return -1;

    return (range >= 120) ? (range / 120) : qMax(1, qAbs(range));
}

void TextFormatter::setZoom(int range) {
    if (!isTextEditSet()) return;

    int boundedRange = qBound(MIN_ZOOM, range, MAX_ZOOM);
    int delta = boundedRange - DEFAULT_ZOOM;

    if (delta > 0) m_textEdit->zoomIn(delta);
    else if (delta < 0) zoomOut(-delta);

}

void TextFormatter::zoomIn(int range) {
    if (!isTextEditSet()) return;
    if (getCurrentZoomValue() + stepForZoom(range) > MAX_ZOOM) return;

    m_textEdit->zoomIn(stepForZoom(range));

}

void TextFormatter::zoomOut(int range) {
    if (!isTextEditSet()) return;
    if (getCurrentZoomValue() - stepForZoom(range) < MIN_ZOOM) return;

    m_textEdit->zoomOut(stepForZoom(range));
}

void TextFormatter::zoomReset() {
    if (!isTextEditSet()) return;

    if (getCurrentZoomValue()) m_textEdit->zoomOut(getCurrentZoomValue());
    else m_textEdit->zoomIn(-getCurrentZoomValue());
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

//==================================================
//                      Font
//==================================================
void TextFormatter::setFontFamily(const QString& family) {
    if (!isTextEditSet()) return;

    QTextCharFormat fmt;
    fmt.setFontFamily(family);

    QTextCursor cursor = m_textEdit->textCursor();

    if (!isTextSelected())
        cursor.select(QTextCursor::Document);

    cursor.mergeCharFormat(fmt);
    m_textEdit->mergeCurrentCharFormat(fmt);
}

void TextFormatter::setHeadingLevel(int level) {
    if (!isTextEditSet()) return;

    QTextCursor cursor = m_textEdit->textCursor();
    cursor.beginEditBlock();

    if (!isTextSelected()) {
        cursor.select(QTextCursor::Document);
    }

    int startPos = cursor.selectionStart();
    int endPos = cursor.selectionEnd();

    // Expand selection to cover full lines from start to end
    cursor.setPosition(startPos);
    cursor.movePosition(QTextCursor::StartOfBlock);
    int blockStart = cursor.position();

    cursor.setPosition(endPos);
    cursor.movePosition(QTextCursor::EndOfBlock);
    int blockEnd = cursor.position();

    cursor.setPosition(blockStart);
    cursor.setPosition(blockEnd, QTextCursor::KeepAnchor);

    QStringList lines = cursor.selectedText().split(QChar::ParagraphSeparator);
    QString prefix = (level >= 1 && level <= 6) ? (QString(level, '#') + " ") : "";

    for (QString &line : lines) {
        // Strip any existing leading '#' markers
        line.remove(QRegularExpression("^#{1,6}\\s*"));
        if (!line.trimmed().isEmpty() && !prefix.isEmpty()) {
            line.prepend(prefix);
        }
    }

    cursor.insertText(lines.join("\n"));
    cursor.endEditBlock();

}

void TextFormatter::toTitle() {
    if (!isTextEditSet())  return;

    setHeadingLevel(1);
}

void TextFormatter::toSubtitle() {
    if (!isTextEditSet()) return;

    setHeadingLevel(2);
}
