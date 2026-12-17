#ifndef PROJECTSERIALIZER_H
#define PROJECTSERIALIZER_H

#include <QByteArray>
#include <QString>
#include <QJsonObject>

namespace gui
{
class ProjectSerializer
{
public:
    static bool save(
        const QString& filePath,
        const QJsonObject& projectData);

    static bool load(
        const QString& filePath,
        QJsonObject& projectData);

    /// Encodes a project as the bytes of a .logisimp file.
    static QByteArray toBytes(const QJsonObject& projectData);

    /// Decodes the bytes of a .logisimp file. Returns false if invalid.
    static bool fromBytes(
        const QByteArray& data,
        QJsonObject& projectData);
};
}

#endif // PROJECTSERIALIZER_H
