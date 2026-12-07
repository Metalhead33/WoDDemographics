#ifndef UTILDIALOGS_HPP
#define UTILDIALOGS_HPP

#include <QJsonDocument>

namespace Util
{
// GUI helpers: prompt the user for a file and read/write JSON or CBOR.
void saveJson(const QJsonDocument& json);
void loadJson(QJsonDocument& json);
QJsonDocument loadJson(void);
}

#endif // UTILDIALOGS_HPP
