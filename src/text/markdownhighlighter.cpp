#include "markdownhighlighter.h"
#include <QTextDocument>
#include <QTextBlock>
#include <algorithm>

MarkdownHighlighter::MarkdownHighlighter(QTextDocument *parent)
    : QSyntaxHighlighter(parent)
{
    m_headingRe = QRegularExpression("^(#{1,6})(\\s+)(.*)$");
    m_quoteRe   = QRegularExpression("^(>\\s?)(.*)$");
    m_fenceRe   = QRegularExpression("^\\s*```");

    // --- Markers ---
    m_hidden.setForeground(Qt::transparent);
    m_hidden.setFontPointSize(0.1);          // nearly zero width
    m_dim.setForeground(QColor("#9aa0a6"));

    // --- Headings (FontSizeAdjustment keeps Zoom working) ---
    const int adjust[6] = { 3, 2, 1, 1, 0, 0 };
    for (int i = 0; i < 6; ++i) {
        m_headings[i].setForeground(QColor("#2b7de9"));
        m_headings[i].setFontWeight(QFont::Bold);
        m_headings[i].setProperty(QTextFormat::FontSizeAdjustment, adjust[i]);
    }

    // --- Blockquote ---
    m_quoteText.setForeground(QColor("#6a737d"));
    m_quoteText.setFontItalic(true);

    // --- Fenced code block ---
    m_codeBlock.setForeground(QColor("#d63384"));
    m_codeBlock.setBackground(QColor("#f4f4f4"));
    m_codeBlock.setFontFamilies({ "Consolas", "Courier New", "monospace" });

    // --- Inline code (processed first) ---
    QTextCharFormat code;
    code.setForeground(QColor("#d63384"));
    code.setBackground(QColor("#f4f4f4"));
    m_codeRule = { QRegularExpression("(`)([^`]+)(`)"), code };

    // --- Other inline rules ---
    QTextCharFormat bold;
    bold.setFontWeight(QFont::Bold);
    m_inlineRules.append({ QRegularExpression("(\\*\\*)(.+?)(\\*\\*)"), bold });

    QTextCharFormat italic;
    italic.setFontItalic(true);
    m_inlineRules.append({
        QRegularExpression("(?<![\\*\\\\])(\\*)(?!\\*)(.+?)(?<![\\*\\\\])(\\*)(?!\\*)"), italic });

    QTextCharFormat strike;
    strike.setFontStrikeOut(true);
    m_inlineRules.append({ QRegularExpression("(~~)(.+?)(~~)"), strike });
}

void MarkdownHighlighter::applyFormat(int start, int count, const QTextCharFormat &fmt)
{
    // Merge instead of replace: formats stack on top of each other
    // (bold + italic, bold inside a heading, etc.)
    for (int i = start; i < start + count; ++i) {
        QTextCharFormat f = format(i);
        f.merge(fmt);
        setFormat(i, 1, f);
    }
}

void MarkdownHighlighter::highlightBlock(const QString &text)
{
    // Markers are hidden everywhere except on the line with the cursor
    const bool active = (currentBlock().blockNumber() == m_activeBlock);
    const QTextCharFormat &marker = (m_hideMarkers && !active) ? m_hidden : m_dim;

    // ---------- Fenced code blocks ```...``` ----------
    const bool wasInCode = (previousBlockState() == InCodeBlock);
    if (m_fenceRe.match(text).hasMatch()) {
        applyFormat(0, text.length(), m_codeBlock);
        applyFormat(0, text.length(), m_dim);       // fence lines are only dimmed, never hidden
        setCurrentBlockState(wasInCode ? Normal : InCodeBlock);  // toggle code state
        return;
    }
    if (wasInCode) {
        // Inside a code block: no markdown parsing at all
        applyFormat(0, text.length(), m_codeBlock);
        setCurrentBlockState(InCodeBlock);
        return;
    }
    setCurrentBlockState(Normal);

    // ---------- Headings ----------
    QRegularExpressionMatch hm = m_headingRe.match(text);
    if (hm.hasMatch()) {
        int level = std::min<int>(hm.capturedLength(1), 6);
        applyFormat(0, text.length(), m_headings[level - 1]);
        // Hide the "#" characters together with the following space
        applyFormat(0, hm.capturedLength(1) + hm.capturedLength(2), marker);
    }

    // ---------- Blockquote ----------
    QRegularExpressionMatch qm = m_quoteRe.match(text);
    if (qm.hasMatch()) {
        applyFormat(qm.capturedStart(2), qm.capturedLength(2), m_quoteText);
        applyFormat(0, qm.capturedLength(1), m_dim);   // keep ">" visible, just dimmed
    }

    // ---------- Inline code: remember ranges so nothing is parsed inside them ----------
    QVector<QPair<int,int>> codeRanges;
    auto it = m_codeRule.pattern.globalMatch(text);
    while (it.hasNext()) {
        auto m = it.next();
        applyFormat(m.capturedStart(), m.capturedLength(), m_codeRule.format);
        applyFormat(m.capturedStart(1), m.capturedLength(1), marker);   // opening backtick
        applyFormat(m.capturedStart(3), m.capturedLength(3), marker);   // closing backtick
        codeRanges.append({ m.capturedStart(), m.capturedStart() + m.capturedLength() });
    }
    auto inCode = [&](int pos) {
        for (const auto &r : std::as_const(codeRanges))
            if (pos >= r.first && pos < r.second) return true;
        return false;
    };

    // ---------- Bold, italic, strikethrough ----------
    for (const InlineRule &rule : std::as_const(m_inlineRules)) {
        auto mi = rule.pattern.globalMatch(text);
        while (mi.hasNext()) {
            auto m = mi.next();
            if (inCode(m.capturedStart())) continue;   // skip matches inside inline code
            applyFormat(m.capturedStart(), m.capturedLength(), rule.format);
            applyFormat(m.capturedStart(1), m.capturedLength(1), marker);  // opening marker
            applyFormat(m.capturedStart(3), m.capturedLength(3), marker);  // closing marker
        }
    }
}

void MarkdownHighlighter::rehighlightBlockByNumber(int number)
{
    if (number < 0 || !document()) return;
    QTextBlock b = document()->findBlockByNumber(number);
    if (b.isValid()) rehighlightBlock(b);
}

void MarkdownHighlighter::setActiveBlock(int blockNumber)
{
    if (blockNumber == m_activeBlock) return;
    const int old = m_activeBlock;
    m_activeBlock = blockNumber;
    // Re-render only the two affected lines: the one the cursor left and the new one
    rehighlightBlockByNumber(old);
    rehighlightBlockByNumber(blockNumber);
}

void MarkdownHighlighter::setHideMarkers(bool hide)
{
    if (m_hideMarkers == hide) return;
    m_hideMarkers = hide;
    rehighlight();   // full re-render of the document
}