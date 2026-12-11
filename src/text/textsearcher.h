#pragma once

#include <QTextCursor>
#include <QString>
#include <QAction>
#include <QLineEdit>
#include <QTextEdit>

struct TextSearcherContext {
    QWidget* searchWidget = nullptr;
    QMenu* searchMenu = nullptr;
    QAction* caseSensitiveAct = nullptr;
    QAction* wholeWordsAct = nullptr;
    QAction* regexAct = nullptr;
    QLineEdit* lineEditSearch = nullptr;
    QTextEdit* editor = nullptr;
};

class TextSearcher
{
public:
    TextSearcher(TextSearcherContext& searcherCtx);

    void setEditor(QTextEdit* editor);

    void findNext();
    void findPrevious();

    void replaceNext(const QString& from, const QString& to);
    void replaceAll(const QString& from, const QString& to);

    void clearExtraSelection();
    void highlighAllFoundText();

    bool isLastLine();

private:
    QTextCursor find(bool backward);

    bool isRegex() const;
    bool isCaseSensitive() const;
    bool isWholeWords() const;

    TextSearcherContext m_searcherCtx;
    QLineEdit* m_searchLine = nullptr;
};

