#pragma once

#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <QRegularExpression>
#include <QVector>

class MarkdownHighlighter : public QSyntaxHighlighter
{
    Q_OBJECT
public:
    explicit MarkdownHighlighter(QTextDocument* parent = nullptr);

    // Block (line) number where the cursor is; markers stay visible on this line
    void setActiveBlock(int blockNumber);
    // Enable/disable hiding of markers
    void setHideMarkers(bool hide);

protected:
    void highlightBlock(const QString& text) override;

private:
    enum BlockState { Normal = 0, InCodeBlock = 1 };

    struct InlineRule {
        QRegularExpression pattern;   // groups: 1 = opening marker, 2 = content, 3 = closing marker
        QTextCharFormat format;       // format applied to the whole match
    };

    void applyFormat(int start, int count, const QTextCharFormat& fmt);
    void rehighlightBlockByNumber(int number);

    QVector<InlineRule> m_inlineRules;
    InlineRule m_codeRule;
    QTextCharFormat m_headings[6];
    QTextCharFormat m_quoteText;
    QTextCharFormat m_codeBlock;
    QTextCharFormat m_hidden;   // hidden marker
    QTextCharFormat m_dim;      // dimmed marker (used on the active line)

    QRegularExpression m_headingRe;
    QRegularExpression m_quoteRe;
    QRegularExpression m_fenceRe;

    int  m_activeBlock = -1;
    bool m_hideMarkers = true;
};