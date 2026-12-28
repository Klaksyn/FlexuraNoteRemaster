#pragma once

#include <QString>
#include <QMap>
#include <QLabel>

#include "../tabs/handletabs.h"

class HandleTabs;

struct TabInfo {
    QString path = "none";
    QString encoding = "none";

    int length = 0;
    int lines = 0;
    int ln = 0;
    int col = 0;
    int pos = 0;
    int zoom = 0;
};

class InfoBar
{
public:
    explicit InfoBar(QLabel* pathL, QLabel* notifL, QLabel* lengthLinesL,
                     QLabel* lnColPosL, QLabel* zoomL, QLabel* encL);

    void setHandleTabs(HandleTabs* handleTabs);
    void setCurrentTab(int indexTab);
    int getCurrentIndexTab() const;

    void setPath(const QString& path);
    QString getPath();
    void clearPath(int indexTab);

    void setNotification(const QString& notif);
    QString getNotification();

    void setEncoding(const QString& enc);
    QString getEncoding(int indexTab);

    void setLength(int length);
    int getLength(int indexTab);

    void setLines(int lines);
    int getLines(int indexTab);

    void setLn(int ln);
    int getLn(int indexTab);

    void setCol(int col);
    int getCol(int indexTab);

    void setPos(int pos);
    int getPos(int indexTab);

    void setZoom(int zoom);
    int getZoom(int indexTab);

private:
    HandleTabs* handleTabs;

    QMap<int, TabInfo> tabsData;
    int currentIndex = -1;
    bool autoClearNotification = true;

    QLabel* pathLabel;
    QLabel* notificationLabel;
    QLabel* lengthLinesLabel;
    QLabel* lnColPosLabel;
    QLabel* zoomLabel;
    QLabel* encodingLabel;
};

