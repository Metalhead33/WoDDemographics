#ifndef ECONOMY_NEEDTYPE_HPP
#define ECONOMY_NEEDTYPE_HPP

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

// Integer compatibility matrix: rows are client buckets, columns are provider
// profile indices. A missing row means "uniform" (every provider is equally
// acceptable). A zero cell is a hard prohibition.
class ServiceMatrix
{
public:
	ServiceMatrix();

	void clear();
	bool hasRow(int clientBucket) const;
	void setRow(int clientBucket, const QList<qint64>& weights);
	QList<qint64> row(int clientBucket) const;
	qint64 weight(int clientBucket, int providerIndex) const;
	qint64 rowTotal(int clientBucket, int providerCount) const;

	QJsonObject toJson() const;
	static ServiceMatrix fromJson(const QJsonObject& json);

private:
	QMap<int, QList<qint64>> rows;
};

class NeedType : public QObject
{
	Q_OBJECT
private:
	int needId = 0;
	QString name;
	PartitionKind partitionBy = PartitionKind::None;
	QSharedPointer<Occupation> serviceOccupation;
	double capacityPerWorker = 1.0;
	double perCapitaDemand = 1.0;
	QList<ProviderProfile> providerProfiles;
	ServiceMatrix matrix;
	QMap<int, double> occupationMultipliers;

public:
	explicit NeedType(QObject* parent = nullptr);
	NeedType(int id, const QString& name, PartitionKind partitionBy,
			 const QSharedPointer<Occupation>& serviceOccupation,
			 double capacityPerWorker, double perCapitaDemand,
			 QObject* parent = nullptr);

	int getNeedId() const;
	void setNeedId(int value);

	QString getName() const;
	void setName(const QString& value);

	PartitionKind getPartitionBy() const;
	void setPartitionBy(PartitionKind value);

	QSharedPointer<Occupation> getServiceOccupation() const;
	void setServiceOccupation(const QSharedPointer<Occupation>& value);

	double getCapacityPerWorker() const;
	void setCapacityPerWorker(double value);

	double getPerCapitaDemand() const;
	void setPerCapitaDemand(double value);

	const QList<ProviderProfile>& getProviderProfiles() const;
	void setProviderProfiles(const QList<ProviderProfile>& value);
	void addProviderProfile(const ProviderProfile& value);

	const ServiceMatrix& getMatrix() const;
	ServiceMatrix& getMatrix();

	const QMap<int, double>& getOccupationMultipliers() const;
	void setOccupationMultipliers(const QMap<int, double>& value);

	int partitionValueFor(const PopGroupKey& key) const;
	qint64 capacityPerWorkerScaled() const;
	qint64 perCapitaDemandScaled() const;
	qint64 occupationMultiplierScaled(int occupationId) const;

	QJsonObject toJson() const;
	static QSharedPointer<NeedType> fromJson(const QJsonObject& json,
											 QObject* parent = nullptr);
};

class NeedRegistry : public QObject
{
	Q_OBJECT
private:
	QMap<int, QSharedPointer<NeedType>> needs;

public:
	explicit NeedRegistry(QObject* parent = nullptr);

	void addNeed(const QSharedPointer<NeedType>& need);
	void removeNeed(int id);
	void clear();
	bool isEmpty() const;
	QSharedPointer<NeedType> getNeed(int id) const;
	QList<QSharedPointer<NeedType>> allNeeds() const;

	QJsonArray saveToJson() const;
	void loadFromJson(const QJsonArray& json);
	QJsonObject toJson() const;
	void fromJson(const QJsonObject& json);
};

} // namespace Economy

#endif // ECONOMY_NEEDTYPE_HPP
