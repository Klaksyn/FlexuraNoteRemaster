#include "textsearcher.h"
#include "../alerts/alerts.h"
#include "../log/log.h"

#include <QRegularExpression>

TextSearcher::TextSearcher(TextSearcherContext& searcherCtx)
    : m_searcherCtx(searcherCtx) {

    m_searchLine = searcherCtx.lineEditSearch;
}

void TextSearcher::setEditor(QTextEdit* editor) {
    if (m_searcherCtx.editor == editor) return;

    clearExtraSelection();
    m_searcherCtx.editor = editor;
}

//==================================================
//                  Helpers
//==================================================
bool TextSearcher::isRegex() const {
    return m_searcherCtx.regexAct && m_searcherCtx.regexAct->isChecked();
}

bool TextSearcher::isCaseSensitive() const {
    return m_searcherCtx.caseSensitiveAct && m_searcherCtx.caseSensitiveAct->isChecked();
}

bool TextSearcher::isWholeWords() const {
    return m_searcherCtx.wholeWordsAct && m_searcherCtx.wholeWordsAct->isChecked();
}

//==================================================
//                  Search
//==================================================
QTextCursor TextSearcher::find(bool backward) {
    if (!m_searcherCtx.editor || !m_searcherCtx.lineEditSearch) return {};

    QString searchText = m_searcherCtx.lineEditSearch->text();
    if (searchText.isEmpty()) return {};

    QTextCursor cursor = m_searcherCtx.editor->textCursor();

    QTextDocument::FindFlags flags;

    if (isCaseSensitive()) flags |= QTextDocument::FindCaseSensitively;
    if (isWholeWords()) flags |= QTextDocument::FindWholeWords;
    if (backward) flags |= QTextDocument::FindBackward;

    QTextCursor foundCursor;

    if (isRegex()) {
        QRegularExpression regex(searchText);
        if (!regex.isValid()) return {};
        if (!isCaseSensitive()) {
            regex.setPatternOptions(QRegularExpression::CaseInsensitiveOption);
        }
        foundCursor = m_searcherCtx.editor->document()->find(regex, cursor, flags);
    } else {
        foundCursor = m_searcherCtx.editor->document()->find(searchText, cursor, flags);
    }

    if (foundCursor.isNull()) {
        cursor.movePosition(backward ? QTextCursor::End : QTextCursor::Start);
        if (m_searcherCtx.regexAct->isChecked()) {
            QRegularExpression regex(searchText);
            if (!isCaseSensitive()) {
                regex.setPatternOptions(QRegularExpression::CaseInsensitiveOption);
            }
            foundCursor = m_searcherCtx.editor->document()->find(regex, cursor, flags);
        } else {
            foundCursor = m_searcherCtx.editor->document()->find(searchText, cursor, flags);
        }
    }

    if (!foundCursor.isNull()) {
        m_searcherCtx.editor->setTextCursor(foundCursor);
    }

    return foundCursor;
}

void TextSearcher::findNext() {
    if (m_searcherCtx.editor == nullptr) return;

    find(false);
}

void TextSearcher::findPrevious() {
    if (m_searcherCtx.editor == nullptr) return;

    find(true);
}

void TextSearcher::clearExtraSelection() {
    if (m_searcherCtx.editor == nullptr) return;

    m_searcherCtx.editor->setExtraSelections({});
}

void TextSearcher::highlighAllFoundText() {
    if (!m_searcherCtx.editor) return;

    if (m_searcherCtx.searchWidget->isHidden()) {
        if (!m_searcherCtx.editor->extraSelections().isEmpty()) {
            clearExtraSelection();
        }
        return;
    }


    QString searchText = m_searcherCtx.lineEditSearch->text();
    QList<QTextEdit::ExtraSelection> extraSelection;

    if (!searchText.isEmpty()) {
        QTextCursor cursor(m_searcherCtx.editor->document());
        QTextCharFormat format;

        format.setBackground(QColor(0, 120, 215, 80));
        cursor.movePosition(QTextCursor::Start);

        QTextDocument::FindFlags flags;
        if (m_searcherCtx.caseSensitiveAct->isChecked()) {
            flags |= QTextDocument::FindCaseSensitively;
        }
        if (m_searcherCtx.wholeWordsAct->isChecked()) {
            flags |= QTextDocument::FindWholeWords;
        }

        while (true) {
            if (m_searcherCtx.regexAct->isChecked()) {
                QRegularExpression regex(searchText);
                if (!m_searcherCtx.caseSensitiveAct->isChecked()) {
                    regex.setPatternOptions(QRegularExpression::CaseInsensitiveOption);
                }
                cursor = m_searcherCtx.editor->document()->find(regex, cursor, flags);
            } else {
                cursor = m_searcherCtx.editor->document()->find(searchText, cursor, flags);
            }

            if (cursor.isNull()) break;

            QTextEdit::ExtraSelection selection;
            selection.format = format;
            selection.cursor = cursor;
            extraSelection.append(selection);
        }
    }

    m_searcherCtx.editor->setExtraSelections(extraSelection);
}


//==================================================
// Replace
//==================================================
void TextSearcher::replaceNext(const QString &from, const QString &to) {
    if (from.isEmpty() || !m_searcherCtx.editor) return;

    QTextCursor cursor = m_searcherCtx.editor->textCursor();
    Qt::CaseSensitivity cs = m_searcherCtx.caseSensitiveAct->isChecked()
                                 ? Qt::CaseSensitive : Qt::CaseInsensitive;

    bool isMatch = m_searcherCtx.regexAct->isChecked()
                       ? cursor.hasSelection()
                       : (cursor.hasSelection() && QString::compare(cursor.selectedText(), from, cs) == 0);

    if (isMatch) {
        cursor.insertText(to);
        m_searcherCtx.editor->setTextCursor(cursor);
    }

    find(false);
}

void TextSearcher::replaceAll(const QString &from, const QString &to) {
    if (!m_searcherCtx.editor || from.isEmpty()) return;

    int countReplaced = 0;

    QTextCursor startCursor(m_searcherCtx.editor->document());
    m_searcherCtx.editor->setTextCursor(startCursor);

    QTextCursor editBlock(m_searcherCtx.editor->document());
    editBlock.beginEditBlock();

    int lastPos = -1;

    while (true) {
        QTextCursor found = find(false);
        if (found.isNull() || found.selectionStart() < lastPos)
            break;

        countReplaced += 1;

        found.insertText(to);
        lastPos = found.position();
        m_searcherCtx.editor->setTextCursor(found);
    }

    Alerts::info("Text info", QObject::tr("%n replacement(s) made", "",  countReplaced));
    editBlock.endEditBlock();

}

