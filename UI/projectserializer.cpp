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

    QJsonDocument document(projectData);

    QByteArray data = document.toJson(QJsonDocument::Indented);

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

    QJsonParseError error;

    QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);

    if(error.error != QJsonParseError::NoError ||
        !document.isObject())
    {
        qWarning() << "Invalid project file";
        return false;
    }

    projectData = document.object();

    return true;
}
