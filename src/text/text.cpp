#include "text.h"

#include <QClipboard>
#include <QObject>

#include "../log/log.h"
#include "../alerts/alerts.h"

Text::Text(QTextEdit* textEdit, const TextSearchContext& searchCtx, QLineEdit* replaceLineEdit)
    : m_textEdit(textEdit)
    , m_textSearchCtx(searchCtx)
    , m_replaceLineEdit(replaceLineEdit) {
}

void Text::setEditor(QTextEdit *editor) {
    m_textEdit = editor;
    m_textSearchCtx.editor = editor;
}

bool Text::isTextEditSet() {
    if (m_textEdit == nullptr) {
        Log::error("Text::Text(parent) was not called before using Text!");
        return false;
    }

    return true;
}

void Text::copy() {
    if (!isTextEditSet()) return;

    m_textEdit->copy();
}
void Text::paste() {
    if (!isTextEditSet()) return;
    if (!m_textEdit->canPaste())
        Alerts::critical("Error inserting text", "Unable to paste; perhaps you are trying to paste something other than text!");

    m_textEdit->paste();
}
void Text::cut() {
    if (!isTextEditSet()) return;

    m_textEdit->cut();
}

void Text::undo() {
    if (!isTextEditSet()) return;

    m_textEdit->undo();
}

void Text::redo() {
    if (!isTextEditSet()) return;

    m_textEdit->redo();
}

void Text::selectAll() {
    if (!isTextEditSet()) return;

    m_textEdit->selectAll();
}
void Text::deleteAll() {
    if (!isTextEditSet()) return;

    m_textEdit->clear();
}

bool Text::isLastLine() {
    if (!isTextEditSet()) return false;

    QTextCursor cursor = m_textEdit->textCursor();

    int currentLine = cursor.blockNumber();
    int totalLines = m_textEdit->document()->blockCount();

    return currentLine == totalLines - 1;
}

//==================================================
// Search
//==================================================
QTextCursor Text::find(bool backward) {
    if (!m_textSearchCtx.editor || !m_textSearchCtx.lineEditSearch) return {};

    QString searchText = m_textSearchCtx.lineEditSearch->text();
    if (searchText.isEmpty()) return {};

    QTextCursor cursor = m_textSearchCtx.editor->textCursor();

    QTextDocument::FindFlags flags;
    if (m_textSearchCtx.caseSensitiveAct->isChecked()) {
        flags |= QTextDocument::FindCaseSensitively;
    }
    if (m_textSearchCtx.wholeWordsAct->isChecked()) {
        flags |= QTextDocument::FindWholeWords;
    }
    if (backward) {
        flags |= QTextDocument::FindBackward;
    }

    QTextCursor foundCursor;

    if (m_textSearchCtx.regexAct->isChecked()) {
        QRegularExpression regex(searchText);
        if (!regex.isValid()) return {};
        if (!m_textSearchCtx.caseSensitiveAct->isChecked()) {
            regex.setPatternOptions(QRegularExpression::CaseInsensitiveOption);
        }
        foundCursor = m_textSearchCtx.editor->document()->find(regex, cursor, flags);
    } else {
        foundCursor = m_textSearchCtx.editor->document()->find(searchText, cursor, flags);
    }

    if (foundCursor.isNull()) {
        cursor.movePosition(backward ? QTextCursor::End : QTextCursor::Start);
        if (m_textSearchCtx.regexAct->isChecked()) {
            QRegularExpression regex(searchText);
            if (!m_textSearchCtx.caseSensitiveAct->isChecked()) {
                regex.setPatternOptions(QRegularExpression::CaseInsensitiveOption);
            }
            foundCursor = m_textSearchCtx.editor->document()->find(regex, cursor, flags);
        } else {
            foundCursor = m_textSearchCtx.editor->document()->find(searchText, cursor, flags);
        }
    }

    if (!foundCursor.isNull()) {
        m_textSearchCtx.editor->setTextCursor(foundCursor);
    }

    return foundCursor;
}

void Text::findNext() {
    if (m_textSearchCtx.editor == nullptr) return;

    find(false);
}

void Text::findPrevious() {
     if (m_textSearchCtx.editor == nullptr) return;

    find(true);
}

void Text::clearExtraSelection() {
     if (m_textSearchCtx.editor == nullptr) return;

    m_textSearchCtx.editor->setExtraSelections({});
}

void Text::highlighAllFoundText() {
    if (!m_textSearchCtx.editor) return;

    if (m_textSearchCtx.searchWidget->isHidden()) {
        if (!m_textSearchCtx.editor->extraSelections().isEmpty()) {
            clearExtraSelection();
        }
        return;
    }


    QString searchText = m_textSearchCtx.lineEditSearch->text();
    QList<QTextEdit::ExtraSelection> extraSelection;

    if (!searchText.isEmpty()) {
        QTextCursor cursor(m_textSearchCtx.editor->document());
        QTextCharFormat format;

        format.setBackground(QColor(0, 120, 215, 80));
        cursor.movePosition(QTextCursor::Start);

        QTextDocument::FindFlags flags;
        if (m_textSearchCtx.caseSensitiveAct->isChecked()) {
            flags |= QTextDocument::FindCaseSensitively;
        }
        if (m_textSearchCtx.wholeWordsAct->isChecked()) {
            flags |= QTextDocument::FindWholeWords;
        }

        while (true) {
            if (m_textSearchCtx.regexAct->isChecked()) {
                QRegularExpression regex(searchText);
                if (!m_textSearchCtx.caseSensitiveAct->isChecked()) {
                    regex.setPatternOptions(QRegularExpression::CaseInsensitiveOption);
                }
                cursor = m_textSearchCtx.editor->document()->find(regex, cursor, flags);
            } else {
                cursor = m_textSearchCtx.editor->document()->find(searchText, cursor, flags);
            }

            if (cursor.isNull()) break;

            QTextEdit::ExtraSelection selection;
            selection.format = format;
            selection.cursor = cursor;
            extraSelection.append(selection);
        }
    }

    m_textSearchCtx.editor->setExtraSelections(extraSelection);
}


//==================================================
// Replace
//==================================================
void Text::replaceNext(const QString &from, const QString &to) {
    if (from.isEmpty() || !m_textSearchCtx.editor) return;

    QTextCursor cursor = m_textSearchCtx.editor->textCursor();
    Qt::CaseSensitivity cs = m_textSearchCtx.caseSensitiveAct->isChecked()
                               ? Qt::CaseSensitive : Qt::CaseInsensitive;

    bool isMatch = m_textSearchCtx.regexAct->isChecked()
                    ? cursor.hasSelection()
                       : (cursor.hasSelection() && QString::compare(cursor.selectedText(), from, cs) == 0);

    if (isMatch) {
        cursor.insertText(to);
        m_textSearchCtx.editor->setTextCursor(cursor);
    }

    find(false);
}

void Text::replaceAll(const QString &from, const QString &to) {
    if (!m_textSearchCtx.editor || from.isEmpty()) return;

    int countReplaced = 0;

    QTextCursor startCursor(m_textSearchCtx.editor->document());
    m_textSearchCtx.editor->setTextCursor(startCursor);

    QTextCursor editBlock(m_textSearchCtx.editor->document());
    editBlock.beginEditBlock();

    int lastPos = -1;

    while (true) {
        QTextCursor found = find(false);
        if (found.isNull() || found.selectionStart() < lastPos)
            break;

        countReplaced += 1;

        found.insertText(to);
        lastPos = found.position();
        m_textSearchCtx.editor->setTextCursor(found);
    }

    //Alerts::info("Text info", QObject::tr("%n replacement(s) made", "",  countReplaced));
    // here notification
    editBlock.endEditBlock();

}


//==================================================
//                      Zoom
//==================================================
int Text::getCurrentZoomValue() {
    if (!isTextEditSet()) return 0;

    return m_textEdit->font().pointSize();
}

void Text::setPointSizeZoom(int size) {
    QFont font = m_textEdit->font();
    font.setPointSize(size);
    m_textEdit->setFont(font);
}

void Text::zoomIn(int range) {
    if (!isTextEditSet()) return;

    int currentSize = getCurrentZoomValue();
    if (currentSize > 0 && currentSize - range > 70)
        return;

    m_textEdit->zoomIn(range);
}

void Text::zoomOut(int range) {
    if (!isTextEditSet()) return;

    int currentSize = getCurrentZoomValue();
    if (currentSize > 0 && currentSize - range < 8)
        return;

    m_textEdit->zoomOut(range);

}

void Text::zoomReset() {
    if (!isTextEditSet()) return;
    QFont font = m_textEdit->font();
    font.setPointSize(12);
    m_textEdit->setFont(font);
}

//==================================================
//                      Styles
//==================================================
void Text::toggleBold() {
    if (!isTextEditSet()) return;

    QTextCursor cursor = m_textEdit->textCursor();
    QTextCharFormat fmt;

    bool isBold = (cursor.charFormat().fontWeight() == QFont::Bold);
    fmt.setFontWeight(isBold ? QFont::Normal : QFont::Bold);

    cursor.mergeCharFormat(fmt);
    m_textEdit->mergeCurrentCharFormat(fmt);
}

void Text::toggleItalic() {
    if (!isTextEditSet()) return;

    QTextCursor cursor = m_textEdit->textCursor();
    QTextCharFormat fmt;

    fmt.setFontItalic(!cursor.charFormat().fontItalic());

    cursor.mergeCharFormat(fmt);
    m_textEdit->mergeCurrentCharFormat(fmt);
}

void Text::toggleUnderline() {
    if (!isTextEditSet()) return;

    QTextCursor cursor = m_textEdit->textCursor();
    QTextCharFormat fmt;

    fmt.setFontUnderline(!cursor.charFormat().fontUnderline());

    cursor.mergeCharFormat(fmt);
    m_textEdit->mergeCurrentCharFormat(fmt);
}

void Text::toggleStrikeOut() {
    if (!isTextEditSet()) return;

    QTextCursor cursor = m_textEdit->textCursor();
    QTextCharFormat fmt;

    fmt.setFontStrikeOut(!cursor.charFormat().fontStrikeOut());

    cursor.mergeCharFormat(fmt);
    m_textEdit->mergeCurrentCharFormat(fmt);
}

bool Text::isBold(QTextCharFormat fmt) {
    return fmt.fontWeight() >= QFont::Bold;
}

bool Text::isItalic(QTextCharFormat fmt) {
    return fmt.fontItalic();
}

bool Text::isUnderline(QTextCharFormat fmt) {
    return fmt.fontUnderline();
}

bool Text::isStrikeOut(QTextCharFormat fmt) {
    return fmt.fontStrikeOut();
}

void Text::alignRight() {
    QTextCursor cursor = m_textEdit->textCursor();
    QTextBlockFormat blockFormat = cursor.blockFormat();

    blockFormat.setAlignment(Qt::AlignRight);
    cursor.setBlockFormat(blockFormat);
    m_textEdit->setTextCursor(cursor);
}

void Text::alignLeft() {
    QTextCursor cursor = m_textEdit->textCursor();
    QTextBlockFormat blockFormat = cursor.blockFormat();

    blockFormat.setAlignment(Qt::AlignLeft);
    cursor.setBlockFormat(blockFormat);
    m_textEdit->setTextCursor(cursor);
}

void Text::alignCenter() {
    QTextCursor cursor = m_textEdit->textCursor();
    QTextBlockFormat blockFormat = cursor.blockFormat();

    blockFormat.setAlignment(Qt::AlignCenter);
    cursor.setBlockFormat(blockFormat);
    m_textEdit->setTextCursor(cursor);
}
