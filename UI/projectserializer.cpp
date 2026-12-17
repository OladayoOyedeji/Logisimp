#include "projectserializer.h"

#include <QFile>
#include <QSaveFile>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QDebug>

bool gui::ProjectSerializer::save(const QString &filePath, const QJsonObject &projectData)
{
    QSaveFile file(filePath);

    if(!file.open(QIODevice::WriteOnly))
    {
        qWarning() << file.errorString();
        return false;
    }

    QByteArray data = toBytes(projectData);

    if(file.write(data) != data.size())
    {
        file.cancelWriting();
        return false;
    }

    return file.commit();
}

bool gui::ProjectSerializer::load(const QString &filePath, QJsonObject &projectData)
{
    QFile file(filePath);

    if(!file.open(QIODevice::ReadOnly))
    {
        qWarning() << file.errorString();
        return false;
    }

    return fromBytes(file.readAll(), projectData);
}

QByteArray gui::ProjectSerializer::toBytes(const QJsonObject &projectData)
{
    return QJsonDocument(projectData).toJson(QJsonDocument::Indented);
}

bool gui::ProjectSerializer::fromBytes(const QByteArray &data, QJsonObject &projectData)
{
    QJsonParseError error;

    QJsonDocument document = QJsonDocument::fromJson(data, &error);

    if(error.error != QJsonParseError::NoError ||
        !document.isObject())
    {
        qWarning() << "Invalid project file";
        return false;
    }

    projectData = document.object();

    return true;
}
