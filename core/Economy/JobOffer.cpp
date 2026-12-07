#include "JobOffer.hpp"

#include "Data/Occupation.hpp"

namespace Economy {

JobOffer::JobOffer(QObject* parent) : QObject(parent)
{
}

int JobOffer::getOfferId() const { return offerId; }
void JobOffer::setOfferId(int value) { offerId = value; }

int JobOffer::getAreaId() const { return areaId; }
void JobOffer::setAreaId(int value) { areaId = value; }

QSharedPointer<Occupation> JobOffer::getOccupation() const { return occupation; }
void JobOffer::setOccupation(const QSharedPointer<Occupation>& value) { occupation = value; }
int JobOffer::getOccupationId() const { return occupation ? occupation->getOccupationID() : 0; }

OfferSource JobOffer::getSource() const { return source; }
void JobOffer::setSource(OfferSource value) { source = value; }

qint64 JobOffer::getFixedCount() const { return fixedCount; }
void JobOffer::setFixedCount(qint64 value) { fixedCount = value; }

int JobOffer::getNeedTypeId() const { return needTypeId; }
void JobOffer::setNeedTypeId(int value) { needTypeId = value; }

int JobOffer::getPartitionValue() const { return partitionValue; }
void JobOffer::setPartitionValue(int value) { partitionValue = value; }

const ProviderProfile& JobOffer::getProviderProfile() const { return providerProfile; }
void JobOffer::setProviderProfile(const ProviderProfile& value) { providerProfile = value; }

bool JobOffer::hasHardOverride() const { return hardOverrideSet; }
const EmploymentConstraint& JobOffer::getHardOverride() const { return hardOverride; }
void JobOffer::setHardOverride(const EmploymentConstraint& value)
{
	hardOverride = value;
	hardOverrideSet = true;
}
void JobOffer::clearHardOverride() { hardOverrideSet = false; }

bool JobOffer::hasSoftOverride() const { return softOverrideSet; }
const EmploymentBias& JobOffer::getSoftOverride() const { return softOverride; }
void JobOffer::setSoftOverride(const EmploymentBias& value)
{
	softOverride = value;
	softOverrideSet = true;
}
void JobOffer::clearSoftOverride() { softOverrideSet = false; }

QJsonObject JobOffer::toJson() const
{
	QJsonObject json;
	json[QStringLiteral("offerId")] = offerId;
	json[QStringLiteral("areaId")] = areaId;
	json[QStringLiteral("occupationID")] = getOccupationId();
	json[QStringLiteral("source")] = toString(source);
	json[QStringLiteral("fixedCount")] = static_cast<double>(fixedCount);
	json[QStringLiteral("needTypeId")] = needTypeId;
	json[QStringLiteral("partitionValue")] = partitionValue;
	json[QStringLiteral("providerProfile")] = providerProfile.toJson();
	if (hardOverrideSet) json[QStringLiteral("hardOverride")] = hardOverride.toJson();
	if (softOverrideSet) json[QStringLiteral("softOverride")] = softOverride.toJson();
	return json;
}

QSharedPointer<JobOffer> JobOffer::fromJson(const QJsonObject& json, QObject* parent)
{
	auto offer = QSharedPointer<JobOffer>(new JobOffer(parent));
	offer->setOfferId(json[QStringLiteral("offerId")].toInt());
	offer->setAreaId(json[QStringLiteral("areaId")].toInt());
	const int occupationId = json[QStringLiteral("occupationID")].toInt();
	if (occupationId)
		offer->setOccupation(QSharedPointer<Occupation>(new Occupation(occupationId)));
	offer->setSource(offerSourceFromString(json[QStringLiteral("source")].toString()));
	offer->setFixedCount(static_cast<qint64>(json[QStringLiteral("fixedCount")].toDouble()));
	offer->setNeedTypeId(json[QStringLiteral("needTypeId")].toInt());
	offer->setPartitionValue(json[QStringLiteral("partitionValue")].toInt());
	offer->setProviderProfile(ProviderProfile::fromJson(json[QStringLiteral("providerProfile")].toObject()));
	if (json.contains(QStringLiteral("hardOverride")))
		offer->setHardOverride(EmploymentConstraint::fromJson(json[QStringLiteral("hardOverride")].toObject()));
	if (json.contains(QStringLiteral("softOverride")))
		offer->setSoftOverride(EmploymentBias::fromJson(json[QStringLiteral("softOverride")].toObject()));
	return offer;
}

Business::Business(QObject* parent) : QObject(parent)
{
}

int Business::getBusinessId() const { return businessId; }
void Business::setBusinessId(int value) { businessId = value; }

QString Business::getName() const { return name; }
void Business::setName(const QString& value) { name = value; }

int Business::getAreaId() const { return areaId; }
void Business::setAreaId(int value) { areaId = value; }

BusinessLocation Business::getLocation() const { return location; }
void Business::setLocation(BusinessLocation value) { location = value; }

int Business::getSupportValue() const { return supportValue; }
void Business::setSupportValue(int value) { supportValue = value; }

const QList<QSharedPointer<JobOffer>>& Business::getOffers() const { return offers; }
void Business::addOffer(const QSharedPointer<JobOffer>& offer)
{
	if (offer) offers.push_back(offer);
}
void Business::clearOffers() { offers.clear(); }

QJsonObject Business::toJson() const
{
	QJsonObject json;
	json[QStringLiteral("businessId")] = businessId;
	json[QStringLiteral("name")] = name;
	json[QStringLiteral("areaId")] = areaId;
	json[QStringLiteral("location")] = toString(location);
	json[QStringLiteral("supportValue")] = supportValue;
	QJsonArray offerArray;
	for (const auto& offer : offers) {
		if (offer) offerArray.append(offer->toJson());
	}
	json[QStringLiteral("offers")] = offerArray;
	return json;
}

QSharedPointer<Business> Business::fromJson(const QJsonObject& json, QObject* parent)
{
	auto business = QSharedPointer<Business>(new Business(parent));
	business->setBusinessId(json[QStringLiteral("businessId")].toInt());
	business->setName(json[QStringLiteral("name")].toString());
	business->setAreaId(json[QStringLiteral("areaId")].toInt());
	business->setLocation(businessLocationFromString(json[QStringLiteral("location")].toString()));
	business->setSupportValue(json[QStringLiteral("supportValue")].toInt());
	for (const QJsonValue& value : json[QStringLiteral("offers")].toArray()) {
		// Owned through the shared pointer; no QObject parent.
		business->addOffer(JobOffer::fromJson(value.toObject()));
	}
	return business;
}

BusinessRegistry::BusinessRegistry(QObject* parent) : QObject(parent)
{
}

void BusinessRegistry::addBusiness(const QSharedPointer<Business>& business)
{
	if (business) businesses.insert(business->getBusinessId(), business);
}

void BusinessRegistry::removeBusiness(int id) { businesses.remove(id); }
void BusinessRegistry::clear() { businesses.clear(); }
bool BusinessRegistry::isEmpty() const { return businesses.isEmpty(); }

QSharedPointer<Business> BusinessRegistry::getBusiness(int id) const
{
	return businesses.value(id);
}

QList<QSharedPointer<Business>> BusinessRegistry::allBusinesses() const
{
	QList<QSharedPointer<Business>> result;
	for (auto it = businesses.constBegin(); it != businesses.constEnd(); ++it) {
		result.push_back(it.value());
	}
	return result;
}

QJsonArray BusinessRegistry::saveToJson() const
{
	QJsonArray array;
	for (auto it = businesses.constBegin(); it != businesses.constEnd(); ++it) {
		if (it.value()) array.append(it.value()->toJson());
	}
	return array;
}

void BusinessRegistry::loadFromJson(const QJsonArray& json)
{
	clear();
	for (const QJsonValue& value : json) {
		// Owned through the shared pointer; no QObject parent.
		addBusiness(Business::fromJson(value.toObject()));
	}
}

QJsonObject BusinessRegistry::toJson() const
{
	QJsonObject json;
	json[QStringLiteral("businesses")] = saveToJson();
	return json;
}

void BusinessRegistry::fromJson(const QJsonObject& json)
{
	loadFromJson(json[QStringLiteral("businesses")].toArray());
}

} // namespace Economy

