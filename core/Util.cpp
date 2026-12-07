#include "Util.hpp"
#include <QMetaProperty>

namespace Util
{

void loadFromJSON(QObject &obj, const QJsonObject& json){
	auto meta = obj.metaObject();
	for (int i = meta->propertyOffset(); i < meta->propertyCount(); ++i)
	{
		QString tname(meta->property(i).name());
		if(json.contains(tname)) meta->property(i).write(&obj,json[tname].toVariant());
	}
}
void saveToJSON(const QObject &obj, QJsonObject& json){
	auto meta = obj.metaObject();
	for (int i = meta->propertyOffset(); i < meta->propertyCount(); ++i)
	{
		QString tname(meta->property(i).name());
		json[tname] = meta->property(i).read(&obj).toJsonValue();
	}
}

}

