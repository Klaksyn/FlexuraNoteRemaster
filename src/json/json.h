#pragma once

#include "../alerts/alerts.h"

#include <QString>
#include <QFile>
#include <QFileInfo>

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>


namespace JSON {
    bool exists(const QString& fileName);
    QString getAbsolutePathJson(const QString& fileName, bool onlyDir = false);
    QString getAbsolutePathSettingJson(bool onlyDir = false);

    void saveData(const QString& fileName, const QString& key, const QString& value);
    void saveData(const QString& fileName, const QString& key, const int& value);

    void saveDataToSetting(const QString& key, const QString& value);
    void saveDataToSetting(const QString& key, const int& value);

    QString getValueFromSetting(const QString& key);


    // in dev
    void changeDataName(const QString& oldName, const QString& newName);
    void changeDataValue(const QString& name, const QString& newValue);
    void deleteData(const QString& name);

    void getAllData();
}