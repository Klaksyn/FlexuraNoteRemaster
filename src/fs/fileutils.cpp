#include "fileutils.h"

#include <QFile>
#include <QDir>
#include <QTextStream>
#include <QPlainTextEdit>
#include <QFileInfo>
#include <QStringList>
#include <QTextBlock>
#include <QTextBlockFormat>

QString FileUtils::readFile(const QString &filePath) {
    if (filePath.isEmpty()) {
        return "";
    }

    QFile file(filePath);

    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        QString fileContent = in.readAll();
        file.close();

        return fileContent;
    }

    // here alert

    return "";
}

QString FileUtils::getFileName(const QString &filePath) {
    if (filePath.isEmpty()) {
        return "";
    }

    QFileInfo fileInfo(filePath);

    return fileInfo.fileName();
}

QString FileUtils::getFileExtension(const QString &filePath) {
    if (filePath.isEmpty()) {
        return "";
    }

    QFileInfo fileInfo(filePath);

    return fileInfo.suffix();
}

/**
 * Shorten the file path
 *
 * @brief FileUtils::shortenPath
 * @param fullPath
 * @param keepFolders
 * @return shortenPath
 */
QString FileUtils::shortenPath(const QString &fullPath, int keepFolders) {
    // Standardize slashes to a consistent format '/'
    QString clean = QDir::fromNativeSeparators(fullPath);
    // Split the path by slashes, ignoring empty parts
    QStringList parts = clean.split('/', Qt::SkipEmptyParts);

    // if the path is short, we'll leave it as it is
    if (parts.size() <= keepFolders + 2) {
        if (clean.size() >= 60) {
            return clean.left(clean.size() / 50) + "/../" + QFileInfo(clean).fileName();
        }

        return clean;
    }

    QStringList result = parts.mid(0, keepFolders);

    result.append("..");
    result.append(parts.last());

    return result.join('/');
}

bool FileUtils::hasAlignment(QTextEdit* editor) {
    if (!editor) return false;

    QTextDocument* doc = editor->document();

    for (QTextBlock block = doc->begin(); block.isValid(); block = block.next()) {
        Qt::Alignment align = block.blockFormat().alignment();

        if (align != Qt::AlignLeft && align != Qt::Alignment()) return true;
    }

    return false;
}

bool FileUtils::hasCustomColor(QTextEdit *editor) {
    if (!editor) return false;

    QTextDocument* doc = editor->document();

    for (QTextBlock block = doc->begin(); block.isValid(); block = block.next()) {
        QTextDocument tempDoc;
        QTextCursor tempCursor(&tempDoc);

        QTextBlockFormat blockFmt = block.blockFormat();
        tempCursor.setBlockFormat(blockFmt);

        for (QTextBlock::iterator it = block.begin(); !it.atEnd(); ++it) {
            QTextFragment frag = it.fragment();
            if (frag.isValid()) {
                QTextCharFormat charFmt = frag.charFormat();
                if (charFmt.hasProperty(QTextFormat::ForegroundBrush)) {
                    return true;
                }
                tempCursor.insertText(frag.text(), charFmt);
            }
        }
    }

    return false;
}

bool FileUtils::hasFormating(QTextEdit* editor) {
    if (!editor) return false;

    QTextDocument* doc = editor->document();
    const int DEFAULT_POINT_SIZE = doc->defaultFont().pointSize();


    for (QTextBlock block = doc->begin(); block.isValid(); block = block.next()) {
        QTextBlockFormat blockFmt = block.blockFormat();

        // block-level formatting (headings, bullet/numered lsists, idents)
        if (blockFmt.headingLevel() > 0 ||
            block.textList() != nullptr ||
            blockFmt.indent() > 0) {
            return true;
        }

        // Chatacter-level formatting (bold, logic, underline, strikeout, links, size
        for (QTextBlock::iterator it = block.begin(); !it.atEnd(); ++it) {
            QTextFragment fragment = it.fragment();
            if (!fragment.isValid()) continue;

            QTextCharFormat charFmt = fragment.charFormat();

            if (charFmt.fontWeight() > QFont::Normal ||
                charFmt.fontItalic() || charFmt.fontUnderline() ||
                charFmt.fontStrikeOut() || charFmt.isAnchor() ||
                charFmt.property(QTextFormat::FontSizeAdjustment).toInt() != 0 ||
                (charFmt.hasProperty(QTextFormat::FontPointSize) &&
                charFmt.fontPointSize() != DEFAULT_POINT_SIZE) ||
                hasAlignment(editor) ||
                hasCustomColor(editor)) {
                return true;
            }
        }
    }

    return false;
}
