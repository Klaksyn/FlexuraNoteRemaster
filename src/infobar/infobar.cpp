#include "infobar.h"

#include "../alerts/alerts.h"

InfoBar::InfoBar(QLabel* pathL, QLabel* notifL, QLabel* lengthLinesL,
                 QLabel* lnColPosL, QLabel* zoomL, QLabel* encL) {
    pathLabel = pathL;
    notificationLabel = notifL;
    lengthLinesL = lengthLinesL;
    lnColPosLabel = lnColPosL;
    zoomLabel = zoomLabel;
    encodingLabel = encL;
}

void InfoBar::setHandleTabs(HandleTabs *handleTabs) {
    this->handleTabs = handleTabs;
}

void InfoBar::setPath(const QString& path) {
    tabsData[handleTabs->getIndexCurrentTab()].path = path;
}
QString InfoBar::getPath() {
    return tabsData.value(handleTabs->getIndexCurrentTab()).path;
}
void InfoBar::clearPath(int index) {

    tabsData.remove(index);

    // shift all tabs to the right of the deleted one one position to the left
    QList<int> keys = tabsData.keys();
    std::sort(keys.begin(), keys.end());

    for (int key : keys) {
        if (key > index)
            tabsData.insert(key - 1, tabsData.take(key));
    }
}

void InfoBar::setNotification(const QString &notif) {
    notificationLabel->setText(notif);
}
QString InfoBar::getNotification() {
    return notificationLabel->text();
}

void InfoBar::setZoom(int zoom) {
    zoomLabel->setText("zoom: " + QString::number(zoom));
}
QString InfoBar::getZoom() {
    return zoomLabel->text();
}