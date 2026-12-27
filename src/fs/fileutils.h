#pragma once

#include <QString>
#include <QTextEdit>

namespace FileUtils {
    QString readFile(const QString& filePath);
    QString getFileName(const QString& filePath);
    QString getFileExtension(const QString& filePath);
    QString shortenPath(const QString& fullPath, int keepFolders = 3);

    bool hasFormating(QTextEdit* editor);
    bool hasAlignment(QTextEdit* editor);
    bool hasCustomColor(QTextEdit* editor);
}