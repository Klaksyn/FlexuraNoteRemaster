#pragma once

#include <QString>
#include <QPlainTextEdit>

class Text {

public:
    Text(QPlainTextEdit* plainTextEdit);

    void findTextAndSelect(QPlainTextEdit* plainTextEdit, QString target);

    void copy();
    void paste();
    void cut();

    void undo();
    void redo();

    void selectAll();
    void deleteAll();

    bool isLastLine();

private:
    bool isPlainTextEditSet();

    QPlainTextEdit* m_plainText = nullptr;
};
