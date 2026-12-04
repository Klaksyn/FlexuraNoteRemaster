#include "text.h"

#include <QClipboard>

#include "../log/log.h"
#include "../alerts/alerts.h"

Text::Text(QPlainTextEdit* plainTextEdit, const TextSearchContext& searchCtx)
    : m_plainText(plainTextEdit)
    , m_textSearchCtx(searchCtx) {
}

void Text::setEditor(QPlainTextEdit *editor) {
    m_plainText = editor;
    m_textSearchCtx.editor = editor;
}

bool Text::isPlainTextEditSet() {
    if (m_plainText == nullptr) {
        Log::error("Text::Text(parent) was not called before using Text!");
        return false;
    }

    return true;
}

void Text::copy() {
    if (!isPlainTextEditSet()) return;

    m_plainText->copy();
}
void Text::paste() {
    if (!isPlainTextEditSet()) return;
    if (!m_plainText->canPaste())
        Alerts::critical("Error inserting text", "Unable to paste; perhaps you are trying to paste something other than text!");

    m_plainText->paste();
}
void Text::cut() {
    if (!isPlainTextEditSet()) return;

    m_plainText->cut();
}

void Text::undo() {
    if (!isPlainTextEditSet()) return;

    m_plainText->undo();
}

void Text::redo() {
    if (!isPlainTextEditSet()) return;

    m_plainText->redo();
}

void Text::selectAll() {
    if (!isPlainTextEditSet()) return;

    m_plainText->selectAll();
}
void Text::deleteAll() {
    if (!isPlainTextEditSet()) return;

    m_plainText->clear();
}

bool Text::isLastLine() {
    if (!isPlainTextEditSet()) return false;

    QTextCursor cursor = m_plainText->textCursor();

    int currentLine = cursor.blockNumber();
    int totalLines = m_plainText->document()->blockCount();

    return currentLine == totalLines - 1;
}

//==================================================
// Search
//==================================================
void Text::find(bool backward) {
    if (!m_textSearchCtx.editor || !m_textSearchCtx.lineEditSearch) return;

    QString searchText = m_textSearchCtx.lineEditSearch->text();
    if (searchText.isEmpty()) return;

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
        if (!regex.isValid()) return;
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
// Zoom
//==================================================
int Text::getCurrentZoomValue() {
    if (!isPlainTextEditSet()) return 0;

    return m_plainText->font().pointSize();
}

void Text::setPointSizeZoom(int size) {
    QFont font = m_plainText->font();
    font.setPointSize(size);
    m_plainText->setFont(font);
}

void Text::zoomIn(int range) {
    if (!isPlainTextEditSet()) return;

    int currentSize = getCurrentZoomValue();
    if (currentSize > 0 && currentSize - range > 70)
        return;

    m_plainText->zoomIn(range);
}

void Text::zoomOut(int range) {
    if (!isPlainTextEditSet()) return;

    int currentSize = getCurrentZoomValue();
    if (currentSize > 0 && currentSize - range < 8)
        return;

    m_plainText->zoomOut(range);

}

void Text::zoomReset() {
    if (!isPlainTextEditSet()) return;
    QFont font = m_plainText->font();
    font.setPointSize(12);
    m_plainText->setFont(font);
}