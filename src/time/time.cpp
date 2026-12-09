#include "time.h"

#include <QDateTime>

QString Time::getCurrentDateAndTime() {
    QDateTime now = QDateTime::currentDateTime();
    return now.toString("dd.MM.yyyy HH:mm:ss");
}