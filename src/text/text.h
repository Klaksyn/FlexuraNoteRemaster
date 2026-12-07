#pragma once

#include <QString>
#include <QFont>
#include <QTextCursor>
#include <QPlainTextEdit>
#include <QLineEdit>
#include <QRegularExpression>

struct TextSearchContext {
    QWidget* searchWidget = nullptr;
    QMenu* searchMenu = nullptr;
    QAction* caseSensitiveAct = nullptr;
    QAction* wholeWordsAct = nullptr;
    QAction* regexAct = nullptr;
    QLineEdit* lineEditSearch = nullptr;
    QPlainTextEdit* editor = nullptr;
};

class Text {

public:
    Text(QPlainTextEdit* plainTextEdit, const TextSearchContext& searchCtx, QLineEdit* replaceLineEdit);

    void setEditor(QPlainTextEdit* editor);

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

private:
    QTextCursor find(bool backward);
    bool isPlainTextEditSet();

    QPlainTextEdit* m_plainText = nullptr;
    TextSearchContext m_textSearchCtx;
    QLineEdit* m_replaceLineEdit = nullptr;
};
