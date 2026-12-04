#include "JSON.h"

bool JSON::exists(const QString& fileName) {
    return QFileInfo::exists(fileName);
}

QString JSON::getAbsolutePathJson(const QString& fileName, bool onlyDir) {
    QFileInfo fileInfo(fileName);

    return onlyDir ?  fileInfo.absolutePath() : fileInfo.absoluteFilePath();
}

QString JSON::getAbsolutePathSettingJson(bool onlyDir) {
    return getAbsolutePathJson("../../data/setting.json", onlyDir);
}


void JSON::saveDataToSetting(const QString& key, const QString& value) {
    QString filePath = getAbsolutePathSettingJson();
    QJsonObject rootObj;

    QFile file(filePath);
    if (file.exists() && file.open(QIODevice::ReadOnly)) {
        QJsonDocument existingDoc = QJsonDocument::fromJson(file.readAll());
        if (existingDoc.isObject()) {
            rootObj = existingDoc.object();
        }
        file.close();
    } else if (!file.exists()) {
        Alerts::critical("Not found JSON", "JSON 'setting' not found!");
        return;
    }

    rootObj[key] = value;

    if (file.open(QIODevice::WriteOnly)) {
        QJsonDocument doc(rootObj);
        file.write(doc.toJson(QJsonDocument::Indented));
        file.close();
    }
}

void JSON::saveDataToSetting(const QString& key, const int& value) {
    saveDataToSetting(key, QString::number(value));
}

void JSON::saveData(const QString& fileName, const QString& key, const QString& value) {
    QString filePath = getAbsolutePathJson(fileName, false);
    QJsonObject rootObj;

    QFile file(filePath);
    if (file.exists() && file.open(QIODevice::ReadOnly)) {
        QJsonDocument existingDoc = QJsonDocument::fromJson(file.readAll());
        if (existingDoc.isObject()) {
            rootObj = existingDoc.object();
        }
        file.close();
    } else if (!file.exists()) {
        Alerts::critical("Not found JSON", "JSON 'setting' not found!");
        return;
    }

    rootObj[key] = value;

    if (file.open(QIODevice::WriteOnly)) {
        QJsonDocument doc(rootObj);
        file.write(doc.toJson(QJsonDocument::Indented));
        file.close();
    }
}

void JSON::saveData(const QString& fileName, const QString& key, const int& value) {
    saveData(fileName, key, QString::number(value));
}

QString JSON::getValueFromSetting(const QString &key) {
    QString filePath = JSON::getAbsolutePathSettingJson();
    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly)) {
        Alerts::critical("Not found JSON", "JSON 'setting' not found!");
        return QString();
    }

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    if (!doc.isObject())
        return QString();

    QJsonObject root = doc.object();

    if (root.contains(key) && root[key].isString())
        return root[key].toString();

    return QString();
}