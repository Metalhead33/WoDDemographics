#include "NeedType.hpp"

#include <algorithm>

#include "Data/Occupation.hpp"

namespace Economy {

ServiceMatrix::ServiceMatrix() = default;

void ServiceMatrix::clear() { rows.clear(); }

bool ServiceMatrix::hasRow(int clientBucket) const { return rows.contains(clientBucket); }

void ServiceMatrix::setRow(int clientBucket, const QList<qint64>& weights)
{
	rows.insert(clientBucket, weights);
}

QList<qint64> ServiceMatrix::row(int clientBucket) const
{
	return rows.value(clientBucket);
}

qint64 ServiceMatrix::weight(int clientBucket, int providerIndex) const
{
	if (rows.contains(clientBucket)) return rows.value(clientBucket).value(providerIndex, 0);
	return kWeightScale; // uniform "don't care" matrix
}

qint64 ServiceMatrix::rowTotal(int clientBucket, int providerCount) const
{
	if (!rows.contains(clientBucket)) return kWeightScale * providerCount;
	qint64 total = 0;
	for (qint64 value : rows.value(clientBucket)) total += value;
	return total;
}

QJsonObject ServiceMatrix::toJson() const
{
	QJsonArray array;
	for (auto it = rows.constBegin(); it != rows.constEnd(); ++it) {
		QJsonArray weights;
		for (qint64 value : it.value()) weights.append(static_cast<double>(value));
		QJsonObject rowJson;
		rowJson[QStringLiteral("client")] = it.key();
		rowJson[QStringLiteral("weights")] = weights;
		array.append(rowJson);
	}
	QJsonObject json;
	json[QStringLiteral("rows")] = array;
	return json;
}

ServiceMatrix ServiceMatrix::fromJson(const QJsonObject& json)
{
	ServiceMatrix matrix;
	for (const QJsonValue& value : json[QStringLiteral("rows")].toArray()) {
		const QJsonObject rowJson = value.toObject();
		const int client = rowJson[QStringLiteral("client")].toInt();
		QList<qint64> weights;
		for (const QJsonValue& weight : rowJson[QStringLiteral("weights")].toArray()) {
			weights.push_back(static_cast<qint64>(weight.toDouble()));
		}
		matrix.setRow(client, weights);
	}
	return matrix;
}

NeedType::NeedType(QObject* parent) : QObject(parent)
{
}

NeedType::NeedType(int id, const QString& name, PartitionKind partitionBy,
				   const QSharedPointer<Occupation>& serviceOccupation,
				   double capacityPerWorker, double perCapitaDemand,
				   QObject* parent)
	: QObject(parent), needId(id), name(name), partitionBy(partitionBy),
	  serviceOccupation(serviceOccupation), capacityPerWorker(capacityPerWorker),
	  perCapitaDemand(perCapitaDemand)
{
}

int NeedType::getNeedId() const { return needId; }
void NeedType::setNeedId(int value) { needId = value; }

QString NeedType::getName() const { return name; }
void NeedType::setName(const QString& value) { name = value; }

PartitionKind NeedType::getPartitionBy() const { return partitionBy; }
void NeedType::setPartitionBy(PartitionKind value) { partitionBy = value; }

QSharedPointer<Occupation> NeedType::getServiceOccupation() const { return serviceOccupation; }
void NeedType::setServiceOccupation(const QSharedPointer<Occupation>& value) { serviceOccupation = value; }

double NeedType::getCapacityPerWorker() const { return capacityPerWorker; }
void NeedType::setCapacityPerWorker(double value) { capacityPerWorker = value; }

double NeedType::getPerCapitaDemand() const { return perCapitaDemand; }
void NeedType::setPerCapitaDemand(double value) { perCapitaDemand = value; }

const QList<ProviderProfile>& NeedType::getProviderProfiles() const { return providerProfiles; }
void NeedType::setProviderProfiles(const QList<ProviderProfile>& value) { providerProfiles = value; }
void NeedType::addProviderProfile(const ProviderProfile& value) { providerProfiles.push_back(value); }

const ServiceMatrix& NeedType::getMatrix() const { return matrix; }
ServiceMatrix& NeedType::getMatrix() { return matrix; }

const QMap<int, double>& NeedType::getOccupationMultipliers() const { return occupationMultipliers; }
void NeedType::setOccupationMultipliers(const QMap<int, double>& value) { occupationMultipliers = value; }

int NeedType::partitionValueFor(const PopGroupKey& key) const
{
	switch (partitionBy) {
	case PartitionKind::Religion:
		return key.religionId;
	case PartitionKind::Race:
		return key.raceId;
	case PartitionKind::AgeGroup:
		return key.ageGroupId;
	case PartitionKind::Gender:
		return key.female ? 2 : 1;
	case PartitionKind::Culture:
		return 0; // reserved; no culture attribute on PopGroupKey yet
	case PartitionKind::None:
	default:
		return 0;
	}
}

qint64 NeedType::capacityPerWorkerScaled() const
{
	return std::max<qint64>(1, scaleWeight(capacityPerWorker));
}

qint64 NeedType::perCapitaDemandScaled() const
{
	return std::max<qint64>(0, scaleWeight(perCapitaDemand));
}

qint64 NeedType::occupationMultiplierScaled(int occupationId) const
{
	if (occupationMultipliers.contains(occupationId))
		return std::max<qint64>(0, scaleWeight(occupationMultipliers.value(occupationId)));
	return kWeightScale;
}

QJsonObject NeedType::toJson() const
{
	QJsonObject json;
	json[QStringLiteral("needId")] = needId;
	json[QStringLiteral("name")] = name;
	json[QStringLiteral("partitionBy")] = toString(partitionBy);
	json[QStringLiteral("serviceOccupationID")] = serviceOccupation ? serviceOccupation->getOccupationID() : 0;
	json[QStringLiteral("capacityPerWorker")] = capacityPerWorker;
	json[QStringLiteral("perCapitaDemand")] = perCapitaDemand;

	QJsonArray profiles;
	for (const ProviderProfile& profile : providerProfiles) profiles.append(profile.toJson());
	json[QStringLiteral("providerProfiles")] = profiles;

	json[QStringLiteral("matrix")] = matrix.toJson();

	QJsonObject multipliers;
	for (auto it = occupationMultipliers.constBegin(); it != occupationMultipliers.constEnd(); ++it) {
		multipliers[QString::number(it.key())] = it.value();
	}
	json[QStringLiteral("occupationMultipliers")] = multipliers;
	return json;
}

QSharedPointer<NeedType> NeedType::fromJson(const QJsonObject& json, QObject* parent)
{
	auto need = QSharedPointer<NeedType>(new NeedType(parent));
	need->setNeedId(json[QStringLiteral("needId")].toInt());
	need->setName(json[QStringLiteral("name")].toString());
	need->setPartitionBy(partitionKindFromString(json[QStringLiteral("partitionBy")].toString()));
	const int occupationId = json[QStringLiteral("serviceOccupationID")].toInt();
	if (occupationId)
		need->setServiceOccupation(QSharedPointer<Occupation>(new Occupation(occupationId)));
	need->setCapacityPerWorker(json[QStringLiteral("capacityPerWorker")].toDouble(1.0));
	need->setPerCapitaDemand(json[QStringLiteral("perCapitaDemand")].toDouble(1.0));

	QList<ProviderProfile> profiles;
	for (const QJsonValue& value : json[QStringLiteral("providerProfiles")].toArray()) {
		profiles.push_back(ProviderProfile::fromJson(value.toObject()));
	}
	need->setProviderProfiles(profiles);
	need->getMatrix() = ServiceMatrix::fromJson(json[QStringLiteral("matrix")].toObject());

	QMap<int, double> multipliers;
	const QJsonObject multiplierJson = json[QStringLiteral("occupationMultipliers")].toObject();
	for (auto it = multiplierJson.constBegin(); it != multiplierJson.constEnd(); ++it) {
		multipliers.insert(it.key().toInt(), it.value().toDouble());
	}
	need->setOccupationMultipliers(multipliers);
	return need;
}

NeedRegistry::NeedRegistry(QObject* parent) : QObject(parent)
{
}

void NeedRegistry::addNeed(const QSharedPointer<NeedType>& need)
{
	if (need) needs.insert(need->getNeedId(), need);
}

void NeedRegistry::removeNeed(int id) { needs.remove(id); }
void NeedRegistry::clear() { needs.clear(); }
bool NeedRegistry::isEmpty() const { return needs.isEmpty(); }

QSharedPointer<NeedType> NeedRegistry::getNeed(int id) const
{
	return needs.value(id);
}

QList<QSharedPointer<NeedType>> NeedRegistry::allNeeds() const
{
	QList<QSharedPointer<NeedType>> result;
	for (auto it = needs.constBegin(); it != needs.constEnd(); ++it) result.push_back(it.value());
	return result;
}

QJsonArray NeedRegistry::saveToJson() const
{
	QJsonArray array;
	for (auto it = needs.constBegin(); it != needs.constEnd(); ++it) {
		if (it.value()) array.append(it.value()->toJson());
	}
	return array;
}

void NeedRegistry::loadFromJson(const QJsonArray& json)
{
	clear();
	for (const QJsonValue& value : json) {
		// Owned through the shared pointer; no QObject parent.
		addNeed(NeedType::fromJson(value.toObject()));
	}
}

QJsonObject NeedRegistry::toJson() const
{
	QJsonObject json;
	json[QStringLiteral("needs")] = saveToJson();
	return json;
}

void NeedRegistry::fromJson(const QJsonObject& json)
{
	loadFromJson(json[QStringLiteral("needs")].toArray());
}

} // namespace Economy

