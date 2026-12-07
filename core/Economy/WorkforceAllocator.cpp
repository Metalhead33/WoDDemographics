#include "WorkforceAllocator.hpp"

#include <algorithm>
#include <limits>
#include <tuple>

#include "../PointerRole.hpp"
#include "../Table/PopTable.hpp"
#include "Data/Area.hpp"
#include "Data/Occupation.hpp"

namespace Economy {

namespace {

qint64 ceilDiv(qint64 value, qint64 divisor)
{
	if (divisor <= 0) return 0;
	if (value <= 0) return 0;
	return (value + divisor - 1) / divisor;
}

bool slotLess(const ServiceSlot& a, const ServiceSlot& b)
{
	return std::tie(a.areaId, a.occupationId, a.needTypeId, a.partitionValue,
					a.providerProfile, a.originKind, a.originId) <
		   std::tie(b.areaId, b.occupationId, b.needTypeId, b.partitionValue,
					b.providerProfile, b.originKind, b.originId);
}

bool locationAllows(BusinessLocation location, const Area& area)
{
	switch (location) {
	case BusinessLocation::Nowhere:
		return false;
	case BusinessLocation::Rural:
		return area.getRural();
	case BusinessLocation::Urban:
		return !area.getRural();
	case BusinessLocation::Anywhere:
		return true;
	}
	return true;
}

} // namespace

QJsonObject NeedBucket::toJson() const
{
	QJsonObject json;
	json[QStringLiteral("needTypeId")] = needTypeId;
	json[QStringLiteral("partitionValue")] = partitionValue;
	json[QStringLiteral("areaId")] = areaId;
	json[QStringLiteral("demand")] = static_cast<double>(demand);
	return json;
}

NeedBucket NeedBucket::fromJson(const QJsonObject& json)
{
	NeedBucket bucket;
	bucket.needTypeId = json[QStringLiteral("needTypeId")].toInt();
	bucket.partitionValue = json[QStringLiteral("partitionValue")].toInt();
	bucket.areaId = json[QStringLiteral("areaId")].toInt();
	bucket.demand = static_cast<qint64>(json[QStringLiteral("demand")].toDouble());
	return bucket;
}

QJsonObject ServiceSlot::toJson() const
{
	QJsonObject json;
	json[QStringLiteral("slotId")] = slotId;
	json[QStringLiteral("areaId")] = areaId;
	json[QStringLiteral("occupationId")] = occupationId;
	json[QStringLiteral("needTypeId")] = needTypeId;
	json[QStringLiteral("partitionValue")] = partitionValue;
	json[QStringLiteral("providerProfile")] = providerProfile.toJson();
	json[QStringLiteral("count")] = static_cast<double>(count);
	json[QStringLiteral("ruleId")] = ruleId;
	json[QStringLiteral("hard")] = hard.toJson();
	json[QStringLiteral("soft")] = soft.toJson();
	return json;
}

ServiceSlot ServiceSlot::fromJson(const QJsonObject& json)
{
	ServiceSlot slot;
	slot.slotId = json[QStringLiteral("slotId")].toInt();
	slot.areaId = json[QStringLiteral("areaId")].toInt();
	slot.occupationId = json[QStringLiteral("occupationId")].toInt();
	slot.needTypeId = json[QStringLiteral("needTypeId")].toInt();
	slot.partitionValue = json[QStringLiteral("partitionValue")].toInt();
	slot.providerProfile = ProviderProfile::fromJson(json[QStringLiteral("providerProfile")].toObject());
	slot.count = static_cast<qint64>(json[QStringLiteral("count")].toDouble());
	slot.ruleId = json[QStringLiteral("ruleId")].toInt();
	slot.hard = EmploymentConstraint::fromJson(json[QStringLiteral("hard")].toObject());
	slot.soft = EmploymentBias::fromJson(json[QStringLiteral("soft")].toObject());
	return slot;
}

QJsonObject Assignment::toJson() const
{
	QJsonObject json;
	json[QStringLiteral("popKey")] = popKey.toJson();
	json[QStringLiteral("slotId")] = slotId;
	json[QStringLiteral("occupationId")] = occupationId;
	json[QStringLiteral("quantity")] = static_cast<double>(quantity);
	return json;
}

Assignment Assignment::fromJson(const QJsonObject& json)
{
	Assignment assignment;
	assignment.popKey = PopGroupKey::fromJson(json[QStringLiteral("popKey")].toObject());
	assignment.slotId = json[QStringLiteral("slotId")].toInt();
	assignment.occupationId = json[QStringLiteral("occupationId")].toInt();
	assignment.quantity = static_cast<qint64>(json[QStringLiteral("quantity")].toDouble());
	return assignment;
}

QJsonObject UnmetDemand::toJson() const
{
	QJsonObject json;
	json[QStringLiteral("slotId")] = slotId;
	json[QStringLiteral("areaId")] = areaId;
	json[QStringLiteral("occupationId")] = occupationId;
	json[QStringLiteral("needTypeId")] = needTypeId;
	json[QStringLiteral("partitionValue")] = partitionValue;
	json[QStringLiteral("quantity")] = static_cast<double>(quantity);
	json[QStringLiteral("reason")] = reason;
	return json;
}

UnmetDemand UnmetDemand::fromJson(const QJsonObject& json)
{
	UnmetDemand unmet;
	unmet.slotId = json[QStringLiteral("slotId")].toInt();
	unmet.areaId = json[QStringLiteral("areaId")].toInt();
	unmet.occupationId = json[QStringLiteral("occupationId")].toInt();
	unmet.needTypeId = json[QStringLiteral("needTypeId")].toInt();
	unmet.partitionValue = json[QStringLiteral("partitionValue")].toInt();
	unmet.quantity = static_cast<qint64>(json[QStringLiteral("quantity")].toDouble());
	unmet.reason = json[QStringLiteral("reason")].toString();
	return unmet;
}

QJsonObject AllocationResult::toJson() const
{
	QJsonArray needArray;
	for (const NeedBucket& bucket : needs) needArray.append(bucket.toJson());

	QJsonArray slotArray;
	for (const ServiceSlot& slot : serviceSlots) slotArray.append(slot.toJson());

	QJsonArray assignmentArray;
	for (const Assignment& assignment : assignments) assignmentArray.append(assignment.toJson());

	QJsonArray unmetArray;
	for (const UnmetDemand& entry : unmet) unmetArray.append(entry.toJson());

	QJsonArray remainingArray;
	for (const PopGroup& group : remainingPool) {
		QJsonObject groupJson;
		groupJson[QStringLiteral("key")] = group.key.toJson();
		groupJson[QStringLiteral("quantity")] = static_cast<double>(group.quantity);
		remainingArray.append(groupJson);
	}

	QJsonObject json;
	json[QStringLiteral("schemaVersion")] = 1;
	json[QStringLiteral("iterations")] = iterations;
	json[QStringLiteral("converged")] = converged;
	json[QStringLiteral("seed")] = static_cast<double>(seed);
	json[QStringLiteral("rngCounter")] = static_cast<double>(rngCounter);
	json[QStringLiteral("needs")] = needArray;
	json[QStringLiteral("slots")] = slotArray;
	json[QStringLiteral("assignments")] = assignmentArray;
	json[QStringLiteral("unmet")] = unmetArray;
	json[QStringLiteral("remainingPool")] = remainingArray;
	return json;
}

AllocationResult AllocationResult::fromJson(const QJsonObject& json)
{
	AllocationResult result;
	result.iterations = json[QStringLiteral("iterations")].toInt();
	result.converged = json[QStringLiteral("converged")].toBool();
	result.seed = static_cast<quint64>(json[QStringLiteral("seed")].toDouble());
	result.rngCounter = static_cast<quint64>(json[QStringLiteral("rngCounter")].toDouble());

	for (const QJsonValue& value : json[QStringLiteral("needs")].toArray())
		result.needs.push_back(NeedBucket::fromJson(value.toObject()));
	for (const QJsonValue& value : json[QStringLiteral("slots")].toArray())
		result.serviceSlots.push_back(ServiceSlot::fromJson(value.toObject()));
	for (const QJsonValue& value : json[QStringLiteral("assignments")].toArray())
		result.assignments.push_back(Assignment::fromJson(value.toObject()));
	for (const QJsonValue& value : json[QStringLiteral("unmet")].toArray())
		result.unmet.push_back(UnmetDemand::fromJson(value.toObject()));
	for (const QJsonValue& value : json[QStringLiteral("remainingPool")].toArray()) {
		const QJsonObject groupJson = value.toObject();
		PopGroup group;
		group.key = PopGroupKey::fromJson(groupJson[QStringLiteral("key")].toObject());
		group.quantity = static_cast<qint64>(groupJson[QStringLiteral("quantity")].toDouble());
		result.remainingPool.push_back(group);
	}
	return result;
}

QList<NeedBucket> WorkforceAllocator::computeNeeds(
	const QList<PopGroup>& pool,
	const QMap<PopGroupKey, QMap<int, qint64>>& occupationDistribution,
	const NeedRegistry& needs,
	bool occupationDependent)
{
	QList<NeedBucket> result;
	const auto needList = needs.allNeeds();
	if (needList.isEmpty()) return result;

	// areaId -> needTypeId -> partition -> demand (fixed-point units)
	QMap<int, QMap<int, QMap<int, qint64>>> demand;

	for (const auto& need : needList) {
		if (!need) continue;
		const qint64 perCapita = need->perCapitaDemandScaled();
		for (const PopGroup& group : pool) {
			qint64 groupDemand = 0;
			if (occupationDependent) {
				const auto distribution = occupationDistribution.value(group.key);
				if (distribution.isEmpty()) {
					groupDemand = group.quantity * perCapita;
				} else {
					for (auto it = distribution.constBegin(); it != distribution.constEnd(); ++it) {
						if (it.value() <= 0) continue;
						const qint64 base = it.value() * perCapita;
						groupDemand += static_cast<qint64>(
							(static_cast<__int128>(base) *
							 need->occupationMultiplierScaled(it.key())) / kWeightScale);
					}
				}
			} else {
				groupDemand = group.quantity * perCapita;
			}
			if (groupDemand <= 0) continue;
			const int partition = need->partitionValueFor(group.key);
			demand[group.key.areaId][need->getNeedId()][partition] += groupDemand;
		}
	}

	for (auto areaIt = demand.constBegin(); areaIt != demand.constEnd(); ++areaIt) {
		for (auto needIt = areaIt.value().constBegin(); needIt != areaIt.value().constEnd(); ++needIt) {
			for (auto partIt = needIt.value().constBegin(); partIt != needIt.value().constEnd(); ++partIt) {
				NeedBucket bucket;
				bucket.areaId = areaIt.key();
				bucket.needTypeId = needIt.key();
				bucket.partitionValue = partIt.key();
				bucket.demand = partIt.value();
				result.push_back(bucket);
			}
		}
	}
	return result;
}

QList<ServiceSlot> WorkforceAllocator::buildSlots(
	const QList<NeedBucket>& needBuckets,
	const QMap<int, QSharedPointer<Area>>& areas,
	const QList<QSharedPointer<Business>>& businesses,
	const EmploymentRuleBook& rules,
	const NeedRegistry& needs,
	QList<UnmetDemand>& unmetOut)
{
	QList<ServiceSlot> serviceSlots;

	// Index need-driven offers by area + need type. Area 0 means global.
	QMap<int, QMap<int, QList<QSharedPointer<JobOffer>>>> enabled;
	QMap<int, QList<QSharedPointer<JobOffer>>> globalEnabled;
	for (const auto& business : businesses) {
		if (!business) continue;
		for (const auto& offer : business->getOffers()) {
			if (!offer || offer->getSource() != OfferSource::NeedDriven) continue;
			if (!offer->getNeedTypeId()) continue;
			const int areaId = offer->getAreaId() ? offer->getAreaId() : business->getAreaId();
			if (!areaId) {
				if (business->getLocation() == BusinessLocation::Nowhere) continue;
				globalEnabled[offer->getNeedTypeId()].push_back(offer);
				continue;
			}
			const QSharedPointer<Area> area = areas.value(areaId);
			if (area && !locationAllows(business->getLocation(), *area)) continue;
			enabled[areaId][offer->getNeedTypeId()].push_back(offer);
		}
	}

	for (const NeedBucket& bucket : needBuckets) {
		auto need = needs.getNeed(bucket.needTypeId);
		if (!need) continue;
		const int occupationId = need->getServiceOccupation()
			? need->getServiceOccupation()->getOccupationID() : 0;
		if (!occupationId) continue;

		const qint64 capacity = need->capacityPerWorkerScaled();
		const qint64 requiredWorkers = ceilDiv(bucket.demand, capacity);

		QList<QSharedPointer<JobOffer>> offers =
			enabled.value(bucket.areaId).value(bucket.needTypeId);
		offers += globalEnabled.value(bucket.needTypeId);
		bool anyOffer = false;
		for (const auto& offer : offers) {
			if (offer->getPartitionValue() == 0 ||
				offer->getPartitionValue() == bucket.partitionValue) {
				anyOffer = true;
				break;
			}
		}
		if (!anyOffer) {
			UnmetDemand unmet;
			unmet.areaId = bucket.areaId;
			unmet.occupationId = occupationId;
			unmet.needTypeId = bucket.needTypeId;
			unmet.partitionValue = bucket.partitionValue;
			unmet.quantity = requiredWorkers;
			unmet.reason = QStringLiteral("no-provider-institution");
			unmetOut.push_back(unmet);
			continue;
		}

		QList<ProviderProfile> profiles = need->getProviderProfiles();
		if (profiles.isEmpty()) profiles.push_back(ProviderProfile());
		const int providerCount = profiles.size();
		const qint64 rowTotal =
			need->getMatrix().rowTotal(bucket.partitionValue, providerCount);
		if (rowTotal <= 0) {
			UnmetDemand unmet;
			unmet.areaId = bucket.areaId;
			unmet.occupationId = occupationId;
			unmet.needTypeId = bucket.needTypeId;
			unmet.partitionValue = bucket.partitionValue;
			unmet.quantity = requiredWorkers;
			unmet.reason = QStringLiteral("no-compatible-provider");
			unmetOut.push_back(unmet);
			continue;
		}

		// Distribute demand across provider profiles (largest remainder).
		QList<qint64> shares(providerCount, 0);
		QList<qint64> remainders(providerCount, 0);
		qint64 assignedDemand = 0;
		for (int i = 0; i < providerCount; ++i) {
			const qint64 weight = need->getMatrix().weight(bucket.partitionValue, i);
			if (weight <= 0) continue;
			const __int128 numerator = static_cast<__int128>(bucket.demand) * weight;
			shares[i] = static_cast<qint64>(numerator / rowTotal);
			remainders[i] = static_cast<qint64>(numerator % rowTotal);
			assignedDemand += shares[i];
		}
		qint64 leftover = bucket.demand - assignedDemand;
		while (leftover > 0) {
			int best = -1;
			for (int i = 0; i < providerCount; ++i) {
				if (need->getMatrix().weight(bucket.partitionValue, i) <= 0) continue;
				if (best < 0) { best = i; continue; }
				if (remainders[i] > remainders[best] ||
					(remainders[i] == remainders[best] && i < best)) {
					best = i;
				}
			}
			if (best < 0) break;
			shares[best] += 1;
			remainders[best] = 0;
			--leftover;
		}

		const QSharedPointer<Area> area = areas.value(bucket.areaId);
		EmploymentConstraint hard;
		EmploymentBias soft;
		int ruleId = 0;
		if (area) {
			auto rule = rules.effectiveRule(*area, occupationId);
			if (rule) {
				hard = rule->getHard();
				soft = rule->getSoft();
				ruleId = rule->getRuleId();
			}
		}

		for (int i = 0; i < providerCount; ++i) {
			if (shares[i] <= 0) continue;
			const qint64 workers = ceilDiv(shares[i], capacity);
			if (workers <= 0) continue;
			ServiceSlot slot;
			slot.areaId = bucket.areaId;
			slot.occupationId = occupationId;
			slot.needTypeId = bucket.needTypeId;
			slot.partitionValue = bucket.partitionValue;
			slot.providerProfile = profiles[i];
			slot.count = workers;
			slot.ruleId = ruleId;
			slot.hard = hard;
			slot.soft = soft;
			slot.originKind = 0;
			slot.originId = bucket.needTypeId * 10000 + i;
			serviceSlots.push_back(slot);
		}
	}

	// Fixed offers: institutions with an authored slot count.
	QList<QSharedPointer<Business>> sortedBusinesses = businesses;
	std::stable_sort(sortedBusinesses.begin(), sortedBusinesses.end(),
		[](const QSharedPointer<Business>& a, const QSharedPointer<Business>& b) {
			if (!a || !b) return bool(a);
			return a->getBusinessId() < b->getBusinessId();
		});

	for (const auto& business : sortedBusinesses) {
		if (!business) continue;
		QList<QSharedPointer<JobOffer>> offers = business->getOffers();
		std::stable_sort(offers.begin(), offers.end(),
			[](const QSharedPointer<JobOffer>& a, const QSharedPointer<JobOffer>& b) {
				if (!a || !b) return bool(a);
				return a->getOfferId() < b->getOfferId();
			});

		for (const auto& offer : offers) {
			if (!offer || offer->getSource() != OfferSource::Fixed) continue;
			if (offer->getFixedCount() <= 0) continue;

			const int areaId = offer->getAreaId() ? offer->getAreaId() : business->getAreaId();
			if (!areaId) continue;
			const int occupationId = offer->getOccupationId();
			if (!occupationId) continue;

			const QSharedPointer<Area> area = areas.value(areaId);
			if (area && !locationAllows(business->getLocation(), *area)) continue;

			EmploymentConstraint hard;
			EmploymentBias soft;
			int ruleId = 0;
			if (area) {
				auto rule = rules.effectiveRule(*area, occupationId);
				if (rule) {
					hard = rule->getHard();
					soft = rule->getSoft();
					ruleId = rule->getRuleId();
				}
			}
			if (offer->hasHardOverride()) hard = offer->getHardOverride();
			if (offer->hasSoftOverride()) soft = offer->getSoftOverride();

			ServiceSlot slot;
			slot.areaId = areaId;
			slot.occupationId = occupationId;
			slot.needTypeId = offer->getNeedTypeId();
			slot.partitionValue = offer->getPartitionValue();
			slot.providerProfile = offer->getProviderProfile();
			slot.count = offer->getFixedCount();
			slot.ruleId = ruleId;
			slot.hard = hard;
			slot.soft = soft;
			slot.originKind = 1;
			slot.originId = business->getBusinessId() * 100000 + offer->getOfferId();
			serviceSlots.push_back(slot);
		}
	}

	std::stable_sort(serviceSlots.begin(), serviceSlots.end(), slotLess);
	for (int i = 0; i < serviceSlots.size(); ++i) serviceSlots[i].slotId = i + 1;
	return serviceSlots;
}

void WorkforceAllocator::allocateSlots(const QList<ServiceSlot>& serviceSlots,
									   const QList<PopGroup>& pool,
									   QList<Assignment>& assignments,
									   QList<UnmetDemand>& unmet,
									   QList<PopGroup>& remainingPool)
{
	QMap<PopGroupKey, qint64> working;
	for (const PopGroup& group : pool) {
		if (group.quantity > 0) working[group.key] += group.quantity;
	}

	struct Candidate {
		PopGroupKey key;
		qint64 available = 0;
		qint64 score = 0;
		qint64 remainder = 0;
		qint64 given = 0;
	};

	for (const ServiceSlot& slot : serviceSlots) {
		if (slot.count <= 0) continue;

		QList<Candidate> candidates;
		for (auto it = working.constBegin(); it != working.constEnd(); ++it) {
			if (it.value() <= 0) continue;
			if (it.key().areaId != slot.areaId) continue;
			if (!slot.providerProfile.matches(it.key())) continue;
			if (!slot.hard.allows(it.key())) continue;
			Candidate candidate;
			candidate.key = it.key();
			candidate.available = it.value();
			// Bias is a per-capita multiplier: representation is proportional
			// to population * bias, not to bias alone.
			const qint64 factor = std::max<qint64>(0, slot.soft.factorFor(it.key()));
			const __int128 rawScore = static_cast<__int128>(factor) * candidate.available;
			candidate.score = rawScore > std::numeric_limits<qint64>::max()
				? std::numeric_limits<qint64>::max()
				: static_cast<qint64>(rawScore);
			candidates.push_back(candidate);
		}

		if (candidates.isEmpty()) {
			UnmetDemand entry;
			entry.slotId = slot.slotId;
			entry.areaId = slot.areaId;
			entry.occupationId = slot.occupationId;
			entry.needTypeId = slot.needTypeId;
			entry.partitionValue = slot.partitionValue;
			entry.quantity = slot.count;
			entry.reason = QStringLiteral("no-qualified-workers");
			unmet.push_back(entry);
			continue;
		}

		qint64 totalScore = 0;
		for (const Candidate& candidate : candidates) totalScore += candidate.score;
		if (totalScore <= 0) {
			for (Candidate& candidate : candidates) candidate.score = 1;
			totalScore = candidates.size();
		}

		qint64 allocated = 0;
		for (Candidate& candidate : candidates) {
			const __int128 numerator = static_cast<__int128>(slot.count) * candidate.score;
			const qint64 share = static_cast<qint64>(numerator / totalScore);
			candidate.remainder = static_cast<qint64>(numerator % totalScore);
			candidate.given = std::min(share, candidate.available);
			allocated += candidate.given;
		}

		qint64 left = slot.count - allocated;
		while (left > 0) {
			int best = -1;
			for (int i = 0; i < candidates.size(); ++i) {
				if (candidates[i].given >= candidates[i].available) continue;
				if (best < 0) { best = i; continue; }
				if (candidates[i].remainder > candidates[best].remainder ||
					(candidates[i].remainder == candidates[best].remainder &&
					 candidates[i].key < candidates[best].key)) {
					best = i;
				}
			}
			if (best < 0) break;
			candidates[best].given += 1;
			candidates[best].remainder = 0;
			--left;
			++allocated;
		}

		for (const Candidate& candidate : candidates) {
			if (candidate.given <= 0) continue;
			Assignment assignment;
			assignment.popKey = candidate.key;
			assignment.slotId = slot.slotId;
			assignment.occupationId = slot.occupationId;
			assignment.quantity = candidate.given;
			assignments.push_back(assignment);
			working[candidate.key] -= candidate.given;
		}

		if (allocated < slot.count) {
			UnmetDemand entry;
			entry.slotId = slot.slotId;
			entry.areaId = slot.areaId;
			entry.occupationId = slot.occupationId;
			entry.needTypeId = slot.needTypeId;
			entry.partitionValue = slot.partitionValue;
			entry.quantity = slot.count - allocated;
			entry.reason = QStringLiteral("insufficient-workers");
			unmet.push_back(entry);
		}
	}

	remainingPool.clear();
	for (auto it = working.constBegin(); it != working.constEnd(); ++it) {
		if (it.value() <= 0) continue;
		PopGroup group;
		group.key = it.key();
		group.quantity = it.value();
		remainingPool.push_back(group);
	}
}

AllocationResult WorkforceAllocator::allocate(
	const QList<PopGroup>& pool,
	const QMap<int, QSharedPointer<Area>>& areas,
	const QList<QSharedPointer<Business>>& businesses,
	const EmploymentRuleBook& rules,
	const NeedRegistry& needs,
	const AllocationConfig& config)
{
	AllocationResult result;
	result.seed = config.seed;

	// Iteration 0: every pop is unemployed (occupation 0).
	QMap<PopGroupKey, QMap<int, qint64>> previous;
	for (const PopGroup& group : pool) {
		if (group.quantity > 0) previous[group.key][0] += group.quantity;
	}

	const int maxIterations = std::max(1, config.maxIterations);
	for (int iteration = 1; iteration <= maxIterations; ++iteration) {
		result.iterations = iteration;

		result.needs = computeNeeds(pool, previous, needs,
									config.occupationDependentNeeds);
		result.assignments.clear();
		result.unmet.clear();
		result.serviceSlots = buildSlots(result.needs, areas, businesses, rules, needs,
								  result.unmet);
		result.remainingPool.clear();
		allocateSlots(result.serviceSlots, pool, result.assignments, result.unmet,
					  result.remainingPool);

		if (!config.occupationDependentNeeds) {
			result.converged = true;
			break;
		}

		QMap<PopGroupKey, QMap<int, qint64>> current;
		for (const Assignment& assignment : result.assignments) {
			current[assignment.popKey][assignment.occupationId] += assignment.quantity;
		}
		for (const PopGroup& group : result.remainingPool) {
			current[group.key][0] += group.quantity;
		}

		if (current == previous) {
			result.converged = true;
			break;
		}
		previous = current;
		if (iteration == maxIterations) result.converged = false;
	}

	return result;
}

AllocationResult WorkforceAllocator::allocate(
	const PopTable& pops,
	const QList<QSharedPointer<Business>>& businesses,
	const EmploymentRuleBook& rules,
	const NeedRegistry& needs,
	const AllocationConfig& config)
{
	QList<PopGroup> pool;
	QMap<int, QSharedPointer<Area>> areas;
	QMap<PopGroupKey, qint64> aggregated;

	for (int row = 0; row < pops.rowCount(); ++row) {
		const QModelIndex index = pops.index(row, 0);
		const QVariant value = pops.data(index, MH::PointerRole);
		auto pop = value.value<QSharedPointer<Pop>>();
		if (!pop) continue;

		PopGroupKey key;
		key.areaId = pop->getAreaID();
		key.raceId = pop->getRaceId();
		key.religionId = pop->getReligionID();
		key.ageGroupId = pop->getAgegroupID();
		key.female = pop->getFemale();
		aggregated[key] += pop->getQuantity();

		if (pop->getArea() && !areas.contains(key.areaId)) {
			areas.insert(key.areaId, pop->getArea());
		}
	}

	for (auto it = aggregated.constBegin(); it != aggregated.constEnd(); ++it) {
		PopGroup group;
		group.key = it.key();
		group.quantity = it.value();
		pool.push_back(group);
	}

	return allocate(pool, areas, businesses, rules, needs, config);
}

} // namespace Economy




