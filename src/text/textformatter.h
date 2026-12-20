#pragma once

#include <QTextCharFormat>
#include <QTextEdit>
#include <QObject>
#include <QColor>

class TextFormatter : public QObject
{
    Q_OBJECT
public:
    explicit TextFormatter();

    void setEditor(QTextEdit* editor);

    //helpers
    bool isTextSelected();

    int getCurrentZoomValue();
    int stepForZoom(int range);
    void setZoom(int range);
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

    void setHeadingLevel(int level);
    void toTitle();
    void toSubtitle();
    void toHeading();
    void toSubheading();
    void toSection();
    void toSubsection();
    void toMainText();

    // colors
    void fillText(QColor color);
    void setColor(QColor color);

private:
    bool isTextEditSet();

    static constexpr int DEFAULT_ZOOM = 12;
    static constexpr int MAX_ZOOM = 80;
    static constexpr int MIN_ZOOM = 8;

    QTextEdit* m_textEdit = nullptr;

};


