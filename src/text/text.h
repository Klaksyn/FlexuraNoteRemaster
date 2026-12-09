#pragma once

#include <QString>
#include <QFont>
#include <QTextCursor>
#include <QTextEdit>
#include <QLineEdit>
#include <QRegularExpression>

struct TextSearchContext {
    QWidget* searchWidget = nullptr;
    QMenu* searchMenu = nullptr;
    QAction* caseSensitiveAct = nullptr;
    QAction* wholeWordsAct = nullptr;
    QAction* regexAct = nullptr;
    QLineEdit* lineEditSearch = nullptr;
    QTextEdit* editor = nullptr;
};

class Text {

public:
    Text(QTextEdit* textEdit, const TextSearchContext& searchCtx, QLineEdit* replaceLineEdit);

    void setEditor(QTextEdit* editor);

    void copy();
    void paste();
    void cut();

    void undo();
    void redo();

    void findNext();
    void findPrevious();
    
    void replaceNext(const QString& from, const QString& to);
    void replaceAll(const QString& from, const QString& to);
    
    void clearExtraSelection();
    void highlighAllFoundText();

    void selectAll();
    void deleteAll();

    bool isLastLine();

    int getCurrentZoomValue();
    void setPointSizeZoom(int size);
    void zoomIn(int range);
    void zoomOut(int range);
    void zoomReset();

    // styles
    void toggleBold();
    void toggleItalic();
    void toggleUnderline();
    void toggleStrikeOut();

    bool isBold(QTextCharFormat fmt);
    bool isItalic(QTextCharFormat fmt);
    bool isUnderline(QTextCharFormat fmt);
    bool isStrikeOut(QTextCharFormat fmt);

    void alignRight();
    void alignLeft();
    void alignCenter();

private:
    QTextCursor find(bool backward);
    bool isTextEditSet();

    QTextEdit* m_textEdit = nullptr;
    TextSearchContext m_textSearchCtx;
    QLineEdit* m_replaceLineEdit = nullptr;
};
