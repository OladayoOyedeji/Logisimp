#ifndef PROJECTSERIALIZER_H
#define PROJECTSERIALIZER_H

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
};
}

#endif // PROJECTSERIALIZER_H
