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
#include <QColor>
#include <QColorDialog>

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
    QTextCursor cursor = m_textEdit->textCursor();
    cursor.beginEditBlock();

    QTextBlockFormat blockFmt = cursor.blockFormat();
    blockFmt.setHeadingLevel(level);
    cursor.setBlockFormat(blockFmt);

    QTextCharFormat charFmt;
    if (level > 0) {
        charFmt.setFontWeight(QFont::Bold);
        const QVector<int> adjustments = {0, 3, 2, 1, 0, -1, -2};
        charFmt.setProperty(QTextFormat::FontSizeAdjustment, adjustments.at(level));
    } else {
        charFmt.setFontWeight(QFont::Normal);
        charFmt.setProperty(QTextFormat::FontSizeAdjustment, 0);
    }

    // remove the hard-coded FontPointSize, if it was previously set
    charFmt.clearProperty(QTextFormat::FontPointSize);

    cursor.select(QTextCursor::BlockUnderCursor);
    cursor.mergeCharFormat(charFmt);

    cursor.clearSelection();
    m_textEdit->setTextCursor(cursor);
    m_textEdit->setCurrentCharFormat(charFmt);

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

void TextFormatter::toHeading() {
    if (!isTextEditSet()) return;

    setHeadingLevel(3);
}

void TextFormatter::toSubheading() {
    if (!isTextEditSet()) return;

    setHeadingLevel(4);
}

void TextFormatter::toSection() {
    if (!isTextEditSet()) return;

    setHeadingLevel(5);
}

void TextFormatter::toSubsection() {
    if (!isTextEditSet()) return;

    setHeadingLevel(6);
}

void TextFormatter::toMainText() {
    if (!isTextEditSet()) return;

    setHeadingLevel(0);
}

//==================================================
//                      Colors
//==================================================
void TextFormatter::fillText(QColor color) {
    if (!isTextEditSet()) return;
    if (!color.isValid()) return;

    QTextCursor cursor = m_textEdit->textCursor();

    if (!isTextSelected())
        cursor.select(QTextCursor::Document);

    QString md = QString("<mark style=\"background-color:%1;\">%2</span>")
                       .arg(color.name(), cursor.selectedText().toHtmlEscaped());
    cursor.insertHtml(md);

}

void TextFormatter::setColor(QColor color) {
    if (!isTextEditSet() && !color.isValid()) return;

    QTextCursor cursor = m_textEdit->textCursor();
    cursor.beginEditBlock();

    QTextCharFormat fmt;
    fmt.setFontWeight(QFont::DemiBold);
    fmt.setForeground(QBrush(QColor(color)));
    // remove the hard-coded FontPointSize, if it was previously set
    fmt.clearProperty(QTextFormat::FontPointSize);

    cursor.select(QTextCursor::BlockUnderCursor);
    cursor.mergeCharFormat(fmt);

    cursor.clearSelection();
    m_textEdit->setTextCursor(cursor);
    m_textEdit->setCurrentCharFormat(fmt);

    cursor.endEditBlock();

}
