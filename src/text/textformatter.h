#pragma once

#include <QTextCharFormat>
#include <QTextEdit>


class TextFormatter
{
public:
    TextFormatter();

    void setEditor(QTextEdit* editor);

    //helpers
    bool isTextSelected();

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

    // font
    void setFontFamily(const QString& family);

private:
    bool isTextEditSet();

    static constexpr int DEFAULT_ZOOM = 12;
    static constexpr int MAX_ZOOM = 70;
    static constexpr int MIN_ZOOM = 8;

    QTextEdit* m_textEdit = nullptr;
};


