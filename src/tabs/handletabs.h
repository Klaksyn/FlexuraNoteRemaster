#pragma once

#include <QString>
#include <QTabWidget>
#include <QPlainTextEdit>
#include <QLabel>

#include "../infobar/infobar.h"
#include "../log/log.h"
#include "../json/json.h"

class HandleTabs
{
public:
    HandleTabs(QTabWidget* tabWidget, InfoBar* infoBar);

    int getIndexCurrentTab();

    void addNewTab();
    void addNewTab(const QString& nameFile, const QString &text);

    void setNameTab(const int &index, const QString& name);

    void closeTab(const int& index);
    void closeCurrentTab();

    QPlainTextEdit* getCurrentEditor();

private:
    QTabWidget* m_tabWidget;
    InfoBar* m_infoBar;
};
