#pragma once

#include <QString>
#include <QWidget>
#include <QTabWidget>
#include <QTextEdit>
#include <QMap>

#include "../infobar/infobar.h"
#include "../tabs/handletabs.h"


class FS {
public:
    FS(QWidget* parent, HandleTabs* handleTabs, InfoBar* infoBar);

    void setRawMode(bool isRawMode);

    void openFile();

    void saveFile();
    void saveMarkdownFile(const QString& filePath);
    void saveHtmlFile(const QString& filePath);
    void saveAsFile();

    void openInFileExplorer(const QString& filePath);

    QString getFullPath(int currentTab);
    QString toMarkdownWithFormatting(QTextDocument* doc);


protected:
    void setFullPath(const int currentTab, const QString& path);

private:
    QWidget* parent = nullptr;
    QTextEdit* textEdit = nullptr;
    HandleTabs* handleTabs = nullptr;
    InfoBar* infoBar = nullptr;

    QMap<int, QString> fullPathToFile;

    bool m_isRawMode = false;
};
