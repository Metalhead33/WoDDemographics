#ifndef ECONOMY_JOBOFFER_HPP
#define ECONOMY_JOBOFFER_HPP

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QObject>
#include <QSharedPointer>
#include <QString>

#include "EconomyTypes.hpp"

class Occupation;

namespace Economy {

// Offers are authored in businesses. A Fixed offer contributes a fixed number
// of worker slots; a NeedDriven offer enables the corresponding need type in
// its area and lets the need registry determine the slot count.
class JobOffer : public QObject
{
	Q_OBJECT
private:
	int offerId = 0;
	int areaId = 0; // 0 = inherit the business area
	QSharedPointer<Occupation> occupation;
	OfferSource source = OfferSource::Fixed;
	qint64 fixedCount = 0;
	int needTypeId = 0;
	int partitionValue = 0;
	ProviderProfile providerProfile;
	bool hardOverrideSet = false;
	EmploymentConstraint hardOverride;
	bool softOverrideSet = false;
	EmploymentBias softOverride;

public:
	explicit JobOffer(QObject* parent = nullptr);

	int getOfferId() const;
	void setOfferId(int value);

	int getAreaId() const;
	void setAreaId(int value);

	QSharedPointer<Occupation> getOccupation() const;
	void setOccupation(const QSharedPointer<Occupation>& value);
	int getOccupationId() const;

	OfferSource getSource() const;
	void setSource(OfferSource value);

	qint64 getFixedCount() const;
	void setFixedCount(qint64 value);

	int getNeedTypeId() const;
	void setNeedTypeId(int value);

	int getPartitionValue() const;
	void setPartitionValue(int value);

	const ProviderProfile& getProviderProfile() const;
	void setProviderProfile(const ProviderProfile& value);

	bool hasHardOverride() const;
	const EmploymentConstraint& getHardOverride() const;
	void setHardOverride(const EmploymentConstraint& value);
	void clearHardOverride();

	bool hasSoftOverride() const;
	const EmploymentBias& getSoftOverride() const;
	void setSoftOverride(const EmploymentBias& value);
	void clearSoftOverride();

	QJsonObject toJson() const;
	static QSharedPointer<JobOffer> fromJson(const QJsonObject& json,
											 QObject* parent = nullptr);
};

class Business : public QObject
{
	Q_OBJECT
private:
	int businessId = 0;
	QString name;
	int areaId = 0;
	BusinessLocation location = BusinessLocation::Anywhere;
	int supportValue = 0;
	QList<QSharedPointer<JobOffer>> offers;

public:
	explicit Business(QObject* parent = nullptr);

	int getBusinessId() const;
	void setBusinessId(int value);

	QString getName() const;
	void setName(const QString& value);

	int getAreaId() const;
	void setAreaId(int value);

	BusinessLocation getLocation() const;
	void setLocation(BusinessLocation value);

	int getSupportValue() const;
	void setSupportValue(int value);

	const QList<QSharedPointer<JobOffer>>& getOffers() const;
	void addOffer(const QSharedPointer<JobOffer>& offer);
	void clearOffers();

	QJsonObject toJson() const;
	static QSharedPointer<Business> fromJson(const QJsonObject& json,
											 QObject* parent = nullptr);
};

class BusinessRegistry : public QObject
{
	Q_OBJECT
private:
	QMap<int, QSharedPointer<Business>> businesses;

public:
	explicit BusinessRegistry(QObject* parent = nullptr);

	void addBusiness(const QSharedPointer<Business>& business);
	void removeBusiness(int id);
	void clear();
	bool isEmpty() const;
	QSharedPointer<Business> getBusiness(int id) const;
	QList<QSharedPointer<Business>> allBusinesses() const;

	QJsonArray saveToJson() const;
	void loadFromJson(const QJsonArray& json);
	QJsonObject toJson() const;
	void fromJson(const QJsonObject& json);
};

} // namespace Economy

#endif // ECONOMY_JOBOFFER_HPP
