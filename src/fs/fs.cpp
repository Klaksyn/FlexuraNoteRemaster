#include "fs.h"

#include <QFile>
#include <QFileInfo>
#include <QFileDialog>
#include <QProcess>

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
                    "open text file","","Text files(*.txt);;Markdown files(*.md);;"
                                                    "All files(*)");

    if (filePath.isEmpty())
        return;

    QString fileName = FileUtils::getFileName(filePath);
    QString fileContent = FileUtils::readFile(filePath);

    handleTabs->addNewTab(filePath, fileContent, m_isRawMode);

    int currentIndexTab = handleTabs->getIndexCurrentTab();

    handleTabs->setNameTab(currentIndexTab, fileName);

    infoBar->setPath(FileUtils::shortenPath(filePath), currentIndexTab);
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
    QString text = handleTabs->getCurrentEditor()->toPlainText();
    QString currentPath = infoBar->getPath(handleTabs->getIndexCurrentTab());

    if (currentPath == "none") {
        saveAsFile();
        return;
    }

    QFile file(currentPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        //Alerts::critical("ERROR", "Could not open file for writing!");
        return;
    }

    QString ext = FileUtils::getFileExtension(currentPath);
    if (ext == "md" || ext == "markdown" && !m_isRawMode) {
        saveMarkdownFile(currentPath);
        return;
    }

    QTextStream out(&file);
    out << text;

    file.close();

}

void FS::saveMarkdownFile(const QString& filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        Log::error("Cannot open the file");
        Alerts::critical("File Error", "Cannot open file");
        return;
    }

    QTextStream out(&file);
    out << handleTabs->getCurrentEditor()->toMarkdown();

    file.close();
}

void FS::saveAsFile() {
    QString text = handleTabs->getCurrentEditor()->toPlainText();

    QString filePath = QFileDialog::getSaveFileName(parent,
            "save text file", "", "Text files(*.txt);;Markdown files(*.md);;"
                                                    "All files(*)");

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        //Alerts::critical("ERROR", "Could not open file for writing!");
        return;
    }

    QString ext = FileUtils::getFileExtension(filePath);

    if (ext == "md" || ext == "markdown" && !m_isRawMode) {
        saveMarkdownFile(filePath);
    } else {
        QTextStream out(&file);
        out << text;
        file.close();
    }

    handleTabs->setNameTab(handleTabs->getIndexCurrentTab(), FileUtils::getFileName(filePath));
    infoBar->setPath(filePath, handleTabs->getIndexCurrentTab());
    setFullPath(handleTabs->getIndexCurrentTab(), filePath);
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

