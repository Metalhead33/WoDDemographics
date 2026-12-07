#ifndef UTIL_HPP
#define UTIL_HPP

#include <QObject>
#include <QJsonObject>

namespace Util
{
// GUI-free helpers: reflect a QObject's Q_PROPERTY values to/from JSON.
void loadFromJSON(QObject& obj, const QJsonObject& json);
void saveToJSON(const QObject& obj, QJsonObject& json);
}

#endif // UTIL_HPP

