#pragma once

#include <QString>
#include <QTabWidget>
#include <QObject>
#include <QPlainTextEdit>
#include <QAbstractButton>
#include <QLabel>

#include "../infobar/infobar.h"
#include "../log/log.h"
#include "../json/json.h"

class InfoBar;

class HandleTabs : public QObject
{
    Q_OBJECT

public:
    HandleTabs(QTabWidget* tabWidget, InfoBar* infoBar);

    int getIndexCurrentTab();

    void addNewTab();
    void addNewTab(const QString& filePath, const QString &text, const bool isRawMode);

    void setNameTab(const int &index, const QString& name);

    void closeTab(const int& index);
    void closeCurrentTab();

    QTextEdit* getCurrentEditor();


private:
    QTabWidget* m_tabWidget;
    InfoBar* m_infoBar;

    QAbstractButton *m_btnBold = nullptr;
    QAbstractButton *m_btnItalic = nullptr;
    QAbstractButton *m_btnUnderline = nullptr;
    QAbstractButton *m_btnStrikeOut = nullptr;

    void initButtons();

signals:
    void editorCreated(QTextEdit* editor);
};
