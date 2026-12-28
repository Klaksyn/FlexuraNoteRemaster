#include "fs.h"

#include <QFile>
#include <QFileInfo>
#include <QFileDialog>
#include <QProcess>
#include <QTextFragment>

#include "../alerts/alerts.h"
#include "fileutils.h"

FS::FS(QWidget* parent,
       HandleTabs* handleTabs,
       InfoBar* infoBar) {

    this->parent = parent;
    this->handleTabs = handleTabs;
    this->infoBar = infoBar;
}

void FS::setRawMode(bool isRawMode) {
    m_isRawMode = isRawMode;
}


//==========================================================
//                          Open
//==========================================================
void FS::openFile() {
    QString filePath = QFileDialog::getOpenFileName(parent,
                    "open text file","","Text files(*.txt);;Markdown files(*.md);;Html files(*.html);;"
                                                    "All files(*)");

    if (filePath.isEmpty())
        return;

    QString fileName = FileUtils::getFileName(filePath);
    QString fileContent = FileUtils::readFile(filePath);

    handleTabs->addNewTab(filePath, fileContent, m_isRawMode);

    int currentIndexTab = handleTabs->getIndexCurrentTab();

    handleTabs->setNameTab(currentIndexTab, fileName);

    infoBar->setPath(FileUtils::shortenPath(filePath));
    setFullPath(handleTabs->getIndexCurrentTab(), filePath);
}

void FS::openInFileExplorer(const QString &filePath) {
    QFileInfo fileInfo(filePath);

#if defined(Q_OS_WIN)
    QStringList args;

    if (!fileInfo.isDir()) {
        args << "/select,";
    }

    args << QDir::toNativeSeparators(filePath);
    QProcess::startDetached("explorer.exe", args);
#elif defined(Q_OS_MAC)
    QStringList args;
    args << "-e" << QString("tell application \"Finder\" to reveal POSIX file \"%1\"").arg(filePath);
    QProcess::execute("/usr/bin/osascript", args);
    args.clear();
    args << "-e" << "tell application \"Finder\" to activate";
    QProcess::execute("/usr/bin/osascript", args);

#else
    // Linux: GNOME/Nautilus, KDE/Dolphin and etc
    QStringList args;
    args << "--session" << "--dest=org.freedesktop.FileManager1"
         << "--type=method_call" << "/org/freedesktop/FileManager1"
         << "org.freedesktop.FileManager1.ShowItems"
         << QString("array:string:file://%1").arg(fileInfo.absoluteFilePath())
         << "string:";
    if (!QProcess::startDetached("dbus-send", args)) {
        // Fallback option: simply open the parent folder
        QDesktopServices::openUrl(QUrl::fromLocalFile(fileInfo.absolutePath()));
    }
#endif

}


//==========================================================
//                          Save
//==========================================================
void FS::saveFile() {
    bool hasFormating = FileUtils::hasFormating(handleTabs->getCurrentEditor());
    QString text = handleTabs->getCurrentEditor()->toPlainText();
    QString currentPath = infoBar->getPath();

    if (currentPath == "none") {
        saveAsFile();
        return;
    }

    if (hasFormating && FileUtils::getFileExtension(currentPath) == "txt") {
        Alerts::warning("Save file", "File not saved! This file contains formatting that isn't supported in plain text (.txt) files. "
                                     "We recommend saving it as a Markdown (.md) file instead.");
        infoBar->setNotification("File not saved! Try saving in another format.");
        return;
    }

    QFile file(currentPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        //Alerts::critical("ERROR", "Could not open file for writing!");
        return;
    }

    QString ext = FileUtils::getFileExtension(currentPath);
    infoBar->setNotification("File saved successfully!");
    if (ext == "md" || ext == "markdown" && !m_isRawMode) {
        saveMarkdownFile(currentPath);
        return;
    } else if (ext == "html" || ext == "htm") {
        saveHtmlFile(currentPath);
        return;
    }

    QTextStream out(&file);
    out << text;

    file.close();

}

void FS::saveMarkdownFile(const QString& filePath) {
    QTextEdit* editor = handleTabs->getCurrentEditor();
    if (!editor) {
        Log::error("No active editor to save");
        Alerts::critical("Save markdown file", "No active editor to save");
        return;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        Log::error("Cannot open the file");
        Alerts::critical("File Error", "Cannot open file");
        return;
    }

    QTextStream out(&file);
    out << toMarkdownWithFormatting(editor->document());

    file.close();
}

void FS::saveHtmlFile(const QString& filePath) {
    QTextEdit* editor = handleTabs->getCurrentEditor();
    if (!editor) {
        Log::error("No active editor to save");
        Alerts::critical("Save markdown file", "No active editor to save");
        return;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        Log::error("Cannot open the file");
        Alerts::critical("File Error", "Cannot open file");
        return;
    }

    QTextStream out(&file);
    out << handleTabs->getCurrentEditor()->toHtml();

    file.close();
}

void FS::saveAsFile() {
    bool hasFormating = FileUtils::hasFormating(handleTabs->getCurrentEditor());

    if (hasFormating) {
        Alerts::warning("Save file", "This file contains formatting that isn't supported in plain text (.txt) files. "
                                     "We recommend saving it as a Markdown (.md) file instead.");
    }

    QString text = handleTabs->getCurrentEditor()->toPlainText();

    QString filePath;
    if (hasFormating) {
        filePath = QFileDialog::getSaveFileName(parent,
                    "save text file", "", "Markdown files(*.md);;Text files(*.txt);;Html files(*.html);;"
                    "All files(*)");
    } else {
        filePath = QFileDialog::getSaveFileName(parent,
                    "save text file", "", "Text files(*.txt);;Markdown files(*.md);;Html files(*.html);;"
                    "All files(*)");
    }


    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        //Alerts::critical("ERROR", "Could not open file for writing!");
        return;
    }

    QString ext = FileUtils::getFileExtension(filePath);

    if (ext == "md" || ext == "markdown" && !m_isRawMode) {
        saveMarkdownFile(filePath);
    } else if (ext == "html" || ext == "htm") {
        saveHtmlFile(filePath);
    } else {
        QTextStream out(&file);
        out << text;
        file.close();
    }

    handleTabs->setNameTab(handleTabs->getIndexCurrentTab(), FileUtils::getFileName(filePath));
    infoBar->setNotification("File saved successfully!");
    infoBar->setPath(filePath);
    setFullPath(handleTabs->getIndexCurrentTab(), filePath);
}

//==========================================================
//               Formatting different style to md
//==========================================================
QString FS::toMarkdownWithFormatting(QTextDocument* doc) {
    if (!doc) return "";

    QStringList outputBlocks;

    for (QTextBlock block = doc->begin(); block.isValid(); block = block.next()) {
        QTextDocument tempDoc;
        QTextCursor tempCursor(&tempDoc);

        QTextBlockFormat blockFmt = block.blockFormat();
        tempCursor.setBlockFormat(blockFmt);

        bool hasCustomColor = false;

        for (QTextBlock::iterator it = block.begin(); !it.atEnd(); ++it) {
            QTextFragment frag = it.fragment();
            if (frag.isValid()) {
                QTextCharFormat charFmt = frag.charFormat();
                if (charFmt.hasProperty(QTextFormat::ForegroundBrush)) {
                    hasCustomColor = true;
                }
                tempCursor.insertText(frag.text(), charFmt);
            }
        }

        Qt::Alignment align = blockFmt.alignment();
        QString alignStr;
        if (align & Qt::AlignHCenter) {
            alignStr = "center";
        } else if (align & Qt::AlignRight) {
            alignStr = "right";
        } else if (align & Qt::AlignJustify) {
            alignStr = "justify";
        }

        int heading = blockFmt.headingLevel();
        QString tag = (heading >= 1 && heading <= 6)
                          ? QString("h%1").arg(heading)
                          : "p";

        // Helper lambda to extract clean inner HTML (which preserves <span style="color:...">)
        auto extractInnerHtml = [&]() -> QString {
            QString html = tempDoc.toHtml();
            QRegularExpression bodyRx("<body[^>]*>(.*)</body>", QRegularExpression::DotMatchesEverythingOption);
            QRegularExpressionMatch match = bodyRx.match(html);
            QString inner = match.hasMatch() ? match.captured(1).trimmed() : block.text().toHtmlEscaped();

            inner.remove(QRegularExpression("^<(p|h[1-6])[^>]*>"));
            inner.remove(QRegularExpression("</(p|h[1-6])>$"));
            return inner;
        };

        if (!alignStr.isEmpty()) {
            // Aligned block: preserves both alignment and any inline colors
            outputBlocks << QString("<%1 align=\"%2\">%3</%1>")
                                .arg(tag, alignStr, extractInnerHtml());
        } else if (hasCustomColor) {
            // Left-aligned block WITH color: keep HTML spans so colors aren't stripped
            if (heading >= 1 && heading <= 6) {
                outputBlocks << QString("%1 %2").arg(QString(heading, '#'), extractInnerHtml());
            } else {
                outputBlocks << extractInnerHtml();
            }
        } else {
            // Plain left-aligned block without colors: pure Markdown
            outputBlocks << tempDoc.toMarkdown().trimmed();
        }
    }

    return outputBlocks.join("\n\n");
}


//==========================================================
//                          Full Path
//==========================================================
void FS::setFullPath(const int currentTab, const QString& path) {
    fullPathToFile[currentTab] = path;
}

QString FS::getFullPath(const int currentTab) {
    return fullPathToFile[currentTab];
}

