#ifndef ECONOMY_WORKFORCEALLOCATOR_HPP
#define ECONOMY_WORKFORCEALLOCATOR_HPP

#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QSharedPointer>
#include <QString>

#include "EconomyTypes.hpp"
#include "EmploymentRule.hpp"
#include "JobOffer.hpp"
#include "NeedType.hpp"

class Area;
class PopTable;

namespace Economy {

struct NeedBucket
{
	int needTypeId = 0;
	int partitionValue = 0;
	int areaId = 0;
	qint64 demand = 0; // fixed-point units, kWeightScale == 1.0

	QJsonObject toJson() const;
	static NeedBucket fromJson(const QJsonObject& json);
};

struct ServiceSlot
{
	int slotId = 0;
	int areaId = 0;
	int occupationId = 0;
	int needTypeId = 0;
	int partitionValue = 0;
	ProviderProfile providerProfile;
	qint64 count = 0;
	int ruleId = 0;
	EmploymentConstraint hard;
	EmploymentBias soft;

	// Internal deterministic ordering; not serialized.
	int originKind = 0;
	int originId = 0;

	QJsonObject toJson() const;
	static ServiceSlot fromJson(const QJsonObject& json);
};

struct Assignment
{
	PopGroupKey popKey;
	int slotId = 0;
	int occupationId = 0;
	qint64 quantity = 0;

	QJsonObject toJson() const;
	static Assignment fromJson(const QJsonObject& json);
};

struct UnmetDemand
{
	int slotId = 0;
	int areaId = 0;
	int occupationId = 0;
	int needTypeId = 0;
	int partitionValue = 0;
	qint64 quantity = 0; // unfilled worker slots
	QString reason;

	QJsonObject toJson() const;
	static UnmetDemand fromJson(const QJsonObject& json);
};

struct AllocationConfig
{
	quint64 seed = 0;
	int maxIterations = 4;
	bool occupationDependentNeeds = false;
	bool useSeededTieBreak = false; // reserved; key order is the default
};

struct AllocationResult
{
	QList<NeedBucket> needs;
	QList<ServiceSlot> serviceSlots;
	QList<Assignment> assignments;
	QList<UnmetDemand> unmet;
	QList<PopGroup> remainingPool;
	int iterations = 0;
	bool converged = true;
	quint64 seed = 0;
	quint64 rngCounter = 0;

	QJsonObject toJson() const;
	static AllocationResult fromJson(const QJsonObject& json);
};

class WorkforceAllocator
{
public:
	// Pure, deterministic core: aggregate pool + area map + businesses.
	static AllocationResult allocate(const QList<PopGroup>& pool,
									 const QMap<int, QSharedPointer<Area>>& areas,
									 const QList<QSharedPointer<Business>>& businesses,
									 const EmploymentRuleBook& rules,
									 const NeedRegistry& needs,
									 const AllocationConfig& config = AllocationConfig());

	// Convenience overload that aggregates a PopTable and its Area pointers.
	static AllocationResult allocate(const PopTable& pops,
									 const QList<QSharedPointer<Business>>& businesses,
									 const EmploymentRuleBook& rules,
									 const NeedRegistry& needs,
									 const AllocationConfig& config = AllocationConfig());

private:
	static QList<NeedBucket> computeNeeds(
		const QList<PopGroup>& pool,
		const QMap<PopGroupKey, QMap<int, qint64>>& occupationDistribution,
		const NeedRegistry& needs,
		bool occupationDependent);

	static QList<ServiceSlot> buildSlots(
		const QList<NeedBucket>& needBuckets,
		const QMap<int, QSharedPointer<Area>>& areas,
		const QList<QSharedPointer<Business>>& businesses,
		const EmploymentRuleBook& rules,
		const NeedRegistry& needs,
		QList<UnmetDemand>& unmetOut);

	static void allocateSlots(const QList<ServiceSlot>& serviceSlots,
							  const QList<PopGroup>& pool,
							  QList<Assignment>& assignments,
							  QList<UnmetDemand>& unmet,
							  QList<PopGroup>& remainingPool);
};

} // namespace Economy

#endif // ECONOMY_WORKFORCEALLOCATOR_HPP
