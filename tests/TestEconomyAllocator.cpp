#include <catch2/catch_test_macros.hpp>

#include <QMap>
#include <QSharedPointer>

#include "Economy/JobOffer.hpp"
#include "Economy/NeedType.hpp"
#include "Economy/WorkforceAllocator.hpp"
#include "TestEconomyCommon.hpp"

using namespace Economy;

namespace {

qint64 assignedFor(const AllocationResult& result, const PopGroupKey& key, int occupationId)
{
	qint64 total = 0;
	for (const Assignment& assignment : result.assignments) {
		if (assignment.popKey == key && assignment.occupationId == occupationId)
			total += assignment.quantity;
	}
	return total;
}

qint64 remainingFor(const AllocationResult& result, const PopGroupKey& key)
{
	for (const PopGroup& group : result.remainingPool) {
		if (group.key == key) return group.quantity;
	}
	return 0;
}

QSharedPointer<Business> makeServiceBusiness(int businessId, int areaId,
											 int needTypeId, int partitionValue = 0)
{
	auto business = QSharedPointer<Business>(new Business());
	business->setBusinessId(businessId);
	business->setAreaId(areaId);
	auto offer = QSharedPointer<JobOffer>(new JobOffer());
	offer->setOfferId(1);
	offer->setSource(OfferSource::NeedDriven);
	offer->setNeedTypeId(needTypeId);
	offer->setPartitionValue(partitionValue);
	business->addOffer(offer);
	return business;
}

QSharedPointer<Business> makeFixedBusiness(int businessId, int areaId,
										   int occupationId, qint64 count)
{
	auto business = QSharedPointer<Business>(new Business());
	business->setBusinessId(businessId);
	business->setAreaId(areaId);
	auto offer = QSharedPointer<JobOffer>(new JobOffer());
	offer->setOfferId(1);
	offer->setSource(OfferSource::Fixed);
	offer->setOccupation(QSharedPointer<Occupation>(new Occupation(occupationId)));
	offer->setFixedCount(count);
	business->addOffer(offer);
	return business;
}

} // namespace

TEST_CASE("Food has no partitionality: any farmer can serve anyone", "[economy][allocator]")
{
	auto country = TestWorld::makeCountry(4);
	auto region = TestWorld::makeRegion(5, country);
	auto area = TestWorld::makeArea(12, region);
	QMap<int, QSharedPointer<Area>> areas;
	areas.insert(12, area);

	auto farmer = TestWorld::makeOccupation(3, QStringLiteral("Farmer"));
	auto food = QSharedPointer<NeedType>(new NeedType(
		1, QStringLiteral("Food"), PartitionKind::None, farmer, 10.0, 1.0));
	food->addProviderProfile(ProviderProfile());

	NeedRegistry needs;
	needs.addNeed(food);

	QList<QSharedPointer<Business>> businesses{makeServiceBusiness(1, 12, 1)};

	const PopGroupKey human{12, 6, 3, 2, false};
	const PopGroupKey dwarf{12, 11, 13, 2, false};
	QList<PopGroup> pool{
		TestWorld::makePopGroup(12, 6, 3, 2, false, 100),
		TestWorld::makePopGroup(12, 11, 13, 2, false, 100)
	};

	EmploymentRuleBook rules;
	AllocationResult result = WorkforceAllocator::allocate(pool, areas, businesses,
														   rules, needs);

	REQUIRE(result.needs.size() == 1);
	REQUIRE(result.needs.first().demand == 200 * kWeightScale);
	REQUIRE(result.serviceSlots.size() == 1);
	REQUIRE(result.serviceSlots.first().count == 20);
	REQUIRE(result.unmet.isEmpty());

	REQUIRE(assignedFor(result, human, 3) == 10);
	REQUIRE(assignedFor(result, dwarf, 3) == 10);
	REQUIRE(remainingFor(result, human) == 90);
	REQUIRE(remainingFor(result, dwarf) == 90);
	REQUIRE(result.iterations == 1);
	REQUIRE(result.converged);
}

TEST_CASE("Religion is hard-partitioned by the client's religion", "[economy][allocator]")
{
	auto country = TestWorld::makeCountry(4);
	auto region = TestWorld::makeRegion(5, country);
	auto area = TestWorld::makeArea(12, region);
	QMap<int, QSharedPointer<Area>> areas;
	areas.insert(12, area);

	auto clergyman = TestWorld::makeOccupation(12, QStringLiteral("Clergyman"));
	auto religion = QSharedPointer<NeedType>(new NeedType(
		2, QStringLiteral("Religion"), PartitionKind::Religion, clergyman, 100.0, 1.0));
	religion->addProviderProfile(TestWorld::makeProfile(0, 3));
	religion->addProviderProfile(TestWorld::makeProfile(0, 13));
	religion->getMatrix().setRow(3, {kWeightScale, 0});
	religion->getMatrix().setRow(13, {0, kWeightScale});

	NeedRegistry needs;
	needs.addNeed(religion);

	QList<QSharedPointer<Business>> businesses{
		makeServiceBusiness(1, 12, 2, 3),
		makeServiceBusiness(2, 12, 2, 13)
	};

	const PopGroupKey titanist{12, 6, 3, 2, false};
	const PopGroupKey dwarven{12, 11, 13, 2, false};
	QList<PopGroup> pool{
		TestWorld::makePopGroup(12, 6, 3, 2, false, 100),
		TestWorld::makePopGroup(12, 11, 13, 2, false, 100)
	};

	EmploymentRuleBook rules;
	AllocationResult result = WorkforceAllocator::allocate(pool, areas, businesses,
														   rules, needs);

	REQUIRE(result.serviceSlots.size() == 2);
	REQUIRE(result.unmet.isEmpty());

	// Each religion gets its own clergy slot, filled only by its own faithful.
	REQUIRE(assignedFor(result, titanist, 12) == 1);
	REQUIRE(assignedFor(result, dwarven, 12) == 1);
	REQUIRE(remainingFor(result, titanist) == 99);
	REQUIRE(remainingFor(result, dwarven) == 99);
}

TEST_CASE("Services are soft-partitioned by client preference", "[economy][allocator]")
{
	auto country = TestWorld::makeCountry(4);
	auto region = TestWorld::makeRegion(5, country);
	auto area = TestWorld::makeArea(12, region);
	QMap<int, QSharedPointer<Area>> areas;
	areas.insert(12, area);

	auto serviceman = TestWorld::makeOccupation(8, QStringLiteral("Serviceman"));
	auto services = QSharedPointer<NeedType>(new NeedType(
		3, QStringLiteral("Services"), PartitionKind::None, serviceman, 10.0, 1.0));
	services->addProviderProfile(TestWorld::makeProfile(6, 0, 0, GenderRule::FemaleOnly));
	services->addProviderProfile(TestWorld::makeProfile(1, 0, 0, GenderRule::FemaleOnly));
	services->getMatrix().setRow(0, {scaleWeight(2.0), kWeightScale});

	NeedRegistry needs;
	needs.addNeed(services);

	QList<QSharedPointer<Business>> businesses{makeServiceBusiness(1, 12, 3)};

	const PopGroupKey humanFemale{12, 6, 3, 2, true};
	const PopGroupKey elfFemale{12, 1, 3, 2, true};
	QList<PopGroup> pool{
		TestWorld::makePopGroup(12, 6, 3, 2, true, 100),
		TestWorld::makePopGroup(12, 1, 3, 2, true, 100)
	};

	EmploymentRuleBook rules;
	AllocationResult result = WorkforceAllocator::allocate(pool, areas, businesses,
														   rules, needs);

	REQUIRE(result.serviceSlots.size() == 2);
	// 200 demand at capacity 10, split 2:1 human:elf, per-profile ceiling.
	REQUIRE(assignedFor(result, humanFemale, 8) == 14);
	REQUIRE(assignedFor(result, elfFemale, 8) == 7);
}

TEST_CASE("Soft bias overrepresents Dwarves in mining", "[economy][allocator]")
{
	auto country = TestWorld::makeCountry(4);
	auto region = TestWorld::makeRegion(5, country);
	auto area = TestWorld::makeArea(12, region);
	QMap<int, QSharedPointer<Area>> areas;
	areas.insert(12, area);

	auto miner = TestWorld::makeOccupation(6, QStringLiteral("Miner"));
	EmploymentBias bias;
	bias.race.insert(11, scaleWeight(3.0)); // Dwarves
	bias.race.insert(1, scaleWeight(0.1));  // Elves

	EmploymentRuleBook rules;
	rules.addRule(QSharedPointer<EmploymentRule>(new EmploymentRule(
		1, EmploymentScope{ScopeType::Global, 0}, miner,
		EmploymentConstraint(), bias)));

	QList<QSharedPointer<Business>> businesses{makeFixedBusiness(1, 12, 6, 100)};
	NeedRegistry needs;

	const PopGroupKey dwarf{12, 11, 13, 2, false};
	const PopGroupKey elf{12, 1, 3, 2, false};
	QList<PopGroup> pool{
		TestWorld::makePopGroup(12, 11, 13, 2, false, 100),
		TestWorld::makePopGroup(12, 1, 3, 2, false, 100)
	};

	AllocationResult result = WorkforceAllocator::allocate(pool, areas, businesses,
														   rules, needs);

	REQUIRE(result.serviceSlots.size() == 1);
	REQUIRE(result.serviceSlots.first().count == 100);
	REQUIRE(assignedFor(result, dwarf, 6) == 97);
	REQUIRE(assignedFor(result, elf, 6) == 3);
}

TEST_CASE("Region rules override country rules for nobles", "[economy][allocator]")
{
	auto country = TestWorld::makeCountry(4, QStringLiteral("Etrand"));
	auto northern = TestWorld::makeRegion(5, country);
	auto plains = TestWorld::makeRegion(6, country);
	auto northArea = TestWorld::makeArea(12, northern);
	auto plainsArea = TestWorld::makeArea(13, plains);

	QMap<int, QSharedPointer<Area>> areas;
	areas.insert(12, northArea);
	areas.insert(13, plainsArea);

	auto noble = TestWorld::makeOccupation(14, QStringLiteral("Noble"));
	EmploymentRuleBook rules;
	rules.addRule(QSharedPointer<EmploymentRule>(new EmploymentRule(
		1, EmploymentScope{ScopeType::Country, 4}, noble,
		TestWorld::makeConstraint({6}, {3}), EmploymentBias())));
	rules.addRule(QSharedPointer<EmploymentRule>(new EmploymentRule(
		2, EmploymentScope{ScopeType::Region, 5}, noble,
		TestWorld::makeConstraint({11}, {13}), EmploymentBias())));

	QList<QSharedPointer<Business>> businesses{
		makeFixedBusiness(1, 12, 14, 10),
		makeFixedBusiness(2, 13, 14, 10)
	};
	NeedRegistry needs;

	const PopGroupKey northDwarf{12, 11, 13, 2, false};
	const PopGroupKey northHuman{12, 6, 3, 2, false};
	const PopGroupKey plainsHuman{13, 6, 3, 2, false};
	const PopGroupKey plainsDwarf{13, 11, 13, 2, false};
	QList<PopGroup> pool{
		TestWorld::makePopGroup(12, 11, 13, 2, false, 50),
		TestWorld::makePopGroup(12, 6, 3, 2, false, 50),
		TestWorld::makePopGroup(13, 6, 3, 2, false, 50),
		TestWorld::makePopGroup(13, 11, 13, 2, false, 50)
	};

	AllocationResult result = WorkforceAllocator::allocate(pool, areas, businesses,
														   rules, needs);

	REQUIRE(assignedFor(result, northDwarf, 14) == 10);
	REQUIRE(assignedFor(result, northHuman, 14) == 0);
	REQUIRE(assignedFor(result, plainsHuman, 14) == 10);
	REQUIRE(assignedFor(result, plainsDwarf, 14) == 0);
}

TEST_CASE("Unfillable slots are reported as unmet demand", "[economy][allocator]")
{
	auto country = TestWorld::makeCountry(4);
	auto region = TestWorld::makeRegion(5, country);
	auto area = TestWorld::makeArea(12, region);
	QMap<int, QSharedPointer<Area>> areas;
	areas.insert(12, area);

	auto noble = TestWorld::makeOccupation(14, QStringLiteral("Noble"));
	EmploymentRuleBook rules;
	rules.addRule(QSharedPointer<EmploymentRule>(new EmploymentRule(
		1, EmploymentScope{ScopeType::Country, 4}, noble,
		TestWorld::makeConstraint({6}, {3}), EmploymentBias())));

	QList<QSharedPointer<Business>> businesses{makeFixedBusiness(1, 12, 14, 10)};
	NeedRegistry needs;

	QList<PopGroup> pool{TestWorld::makePopGroup(12, 11, 13, 2, false, 50)};

	AllocationResult result = WorkforceAllocator::allocate(pool, areas, businesses,
														   rules, needs);

	REQUIRE(result.assignments.isEmpty());
	REQUIRE(result.unmet.size() == 1);
	REQUIRE(result.unmet.first().quantity == 10);
	REQUIRE(result.unmet.first().reason == QStringLiteral("no-qualified-workers"));
	REQUIRE(remainingFor(result, PopGroupKey{12, 11, 13, 2, false}) == 50);
}

TEST_CASE("Allocation is deterministic and its state round-trips", "[economy][allocator]")
{
	auto country = TestWorld::makeCountry(4);
	auto region = TestWorld::makeRegion(5, country);
	auto area = TestWorld::makeArea(12, region);
	QMap<int, QSharedPointer<Area>> areas;
	areas.insert(12, area);

	auto farmer = TestWorld::makeOccupation(3, QStringLiteral("Farmer"));
	auto food = QSharedPointer<NeedType>(new NeedType(
		1, QStringLiteral("Food"), PartitionKind::None, farmer, 10.0, 1.0));
	food->addProviderProfile(ProviderProfile());
	NeedRegistry needs;
	needs.addNeed(food);

	QList<QSharedPointer<Business>> businesses{makeServiceBusiness(1, 12, 1)};
	QList<PopGroup> pool{
		TestWorld::makePopGroup(12, 6, 3, 2, false, 100),
		TestWorld::makePopGroup(12, 11, 13, 2, false, 100)
	};
	EmploymentRuleBook rules;

	AllocationConfig config;
	config.seed = 42;
	const AllocationResult first = WorkforceAllocator::allocate(pool, areas, businesses,
																rules, needs, config);
	const AllocationResult second = WorkforceAllocator::allocate(pool, areas, businesses,
																 rules, needs, config);

	REQUIRE(first.toJson() == second.toJson());
	REQUIRE(first.seed == 42);

	const AllocationResult restored = AllocationResult::fromJson(first.toJson());
	REQUIRE(restored.toJson() == first.toJson());
	REQUIRE(restored.iterations == first.iterations);
	REQUIRE(restored.assignments.size() == first.assignments.size());

	// Conservation: every pop is either assigned or left in the pool.
	for (const PopGroup& group : pool) {
		REQUIRE(assignedFor(first, group.key, 3) + remainingFor(first, group.key) ==
				group.quantity);
	}
}

TEST_CASE("Occupation-dependent needs converge with a bounded fixed point",
		  "[economy][allocator]")
{
	auto country = TestWorld::makeCountry(4);
	auto region = TestWorld::makeRegion(5, country);
	auto area = TestWorld::makeArea(12, region);
	QMap<int, QSharedPointer<Area>> areas;
	areas.insert(12, area);

	auto farmer = TestWorld::makeOccupation(3, QStringLiteral("Farmer"));
	auto food = QSharedPointer<NeedType>(new NeedType(
		1, QStringLiteral("Food"), PartitionKind::None, farmer, 10.0, 1.0));
	food->addProviderProfile(ProviderProfile());
	food->setOccupationMultipliers({{3, 1.5}});
	NeedRegistry needs;
	needs.addNeed(food);

	QList<QSharedPointer<Business>> businesses{makeServiceBusiness(1, 12, 1)};
	const PopGroupKey human{12, 6, 3, 2, false};
	QList<PopGroup> pool{TestWorld::makePopGroup(12, 6, 3, 2, false, 100)};
	EmploymentRuleBook rules;

	AllocationConfig singlePass;
	singlePass.occupationDependentNeeds = false;
	const AllocationResult single = WorkforceAllocator::allocate(pool, areas, businesses,
																 rules, needs, singlePass);
	REQUIRE(single.iterations == 1);
	REQUIRE(assignedFor(single, human, 3) == 10);

	AllocationConfig fixedPoint;
	fixedPoint.occupationDependentNeeds = true;
	fixedPoint.maxIterations = 4;
	const AllocationResult result = WorkforceAllocator::allocate(pool, areas, businesses,
																 rules, needs, fixedPoint);

	REQUIRE(result.iterations == 3);
	REQUIRE(result.converged);
	REQUIRE(assignedFor(result, human, 3) == 11);
	REQUIRE(remainingFor(result, human) == 89);
}

TEST_CASE("JobOffer and Business JSON round-trip", "[economy][offers]")
{
	JobOffer offer;
	offer.setOfferId(7);
	offer.setAreaId(12);
	offer.setOccupation(QSharedPointer<Occupation>(new Occupation(6)));
	offer.setSource(OfferSource::Fixed);
	offer.setFixedCount(200);
	offer.setNeedTypeId(3);
	offer.setPartitionValue(13);
	offer.setProviderProfile(TestWorld::makeProfile(11, 13, 2, GenderRule::MaleOnly));
	offer.setHardOverride(TestWorld::makeConstraint({11}, {13}));
	EmploymentBias soft;
	soft.race.insert(11, scaleWeight(2.0));
	offer.setSoftOverride(soft);

	const QJsonObject offerJson = offer.toJson();
	auto restoredOffer = JobOffer::fromJson(offerJson);
	REQUIRE(restoredOffer);
	REQUIRE(restoredOffer->getOfferId() == 7);
	REQUIRE(restoredOffer->getSource() == OfferSource::Fixed);
	REQUIRE(restoredOffer->getFixedCount() == 200);
	REQUIRE(restoredOffer->hasHardOverride());
	REQUIRE(restoredOffer->hasSoftOverride());
	REQUIRE(restoredOffer->toJson() == offerJson);

	auto business = QSharedPointer<Business>(new Business());
	business->setBusinessId(1);
	business->setName(QStringLiteral("Northern Mines"));
	business->setAreaId(12);
	business->setLocation(BusinessLocation::Rural);
	business->setSupportValue(5);
	business->addOffer(JobOffer::fromJson(offerJson));

	const QJsonObject businessJson = business->toJson();
	auto restoredBusiness = Business::fromJson(businessJson);
	REQUIRE(restoredBusiness);
	REQUIRE(restoredBusiness->getBusinessId() == 1);
	REQUIRE(restoredBusiness->getName() == QStringLiteral("Northern Mines"));
	REQUIRE(restoredBusiness->getOffers().size() == 1);
	REQUIRE(restoredBusiness->getOffers().first()->getOfferId() == 7);
	REQUIRE(restoredBusiness->toJson() == businessJson);

	BusinessRegistry registry;
	registry.addBusiness(restoredBusiness);
	const QJsonArray saved = registry.saveToJson();
	BusinessRegistry restoredRegistry;
	restoredRegistry.loadFromJson(saved);
	REQUIRE(restoredRegistry.getBusiness(1));
	REQUIRE(restoredRegistry.toJson() == registry.toJson());
}

TEST_CASE("Global need-driven offers apply to every area", "[economy][allocator]")
{
	auto country = TestWorld::makeCountry(4);
	auto regionA = TestWorld::makeRegion(5, country);
	auto regionB = TestWorld::makeRegion(6, country);
	auto areaA = TestWorld::makeArea(12, regionA);
	auto areaB = TestWorld::makeArea(13, regionB);
	QMap<int, QSharedPointer<Area>> areas;
	areas.insert(12, areaA);
	areas.insert(13, areaB);

	auto farmer = TestWorld::makeOccupation(3, QStringLiteral("Farmer"));
	auto food = QSharedPointer<NeedType>(new NeedType(
		1, QStringLiteral("Food"), PartitionKind::None, farmer, 10.0, 1.0));
	food->addProviderProfile(ProviderProfile());
	NeedRegistry needs;
	needs.addNeed(food);

	// Business area 0 + offer area 0 => global need-driven offer.
	QList<QSharedPointer<Business>> businesses{makeServiceBusiness(1, 0, 1)};

	const PopGroupKey groupA{12, 6, 3, 2, false};
	const PopGroupKey groupB{13, 6, 3, 2, false};
	QList<PopGroup> pool{
		TestWorld::makePopGroup(12, 6, 3, 2, false, 100),
		TestWorld::makePopGroup(13, 6, 3, 2, false, 100)
	};

	EmploymentRuleBook rules;
	AllocationResult result = WorkforceAllocator::allocate(pool, areas, businesses,
														   rules, needs);

	REQUIRE(result.needs.size() == 2);
	REQUIRE(result.serviceSlots.size() == 2);
	REQUIRE(assignedFor(result, groupA, 3) == 10);
	REQUIRE(assignedFor(result, groupB, 3) == 10);
}

TEST_CASE("Bias is applied per capita, not per group", "[economy][allocator]")
{
	auto country = TestWorld::makeCountry(4);
	auto region = TestWorld::makeRegion(5, country);
	auto area = TestWorld::makeArea(12, region);
	QMap<int, QSharedPointer<Area>> areas;
	areas.insert(12, area);

	auto miner = TestWorld::makeOccupation(6, QStringLiteral("Miner"));
	EmploymentBias bias;
	bias.race.insert(11, scaleWeight(2.0)); // Dwarves are 2x per capita

	EmploymentRuleBook rules;
	rules.addRule(QSharedPointer<EmploymentRule>(new EmploymentRule(
		1, EmploymentScope{ScopeType::Global, 0}, miner,
		EmploymentConstraint(), bias)));

	QList<QSharedPointer<Business>> businesses{makeFixedBusiness(1, 12, 6, 100)};
	NeedRegistry needs;

	const PopGroupKey dwarf{12, 11, 13, 2, false};
	const PopGroupKey human{12, 6, 3, 2, false};
	QList<PopGroup> pool{
		TestWorld::makePopGroup(12, 11, 13, 2, false, 100),
		TestWorld::makePopGroup(12, 6, 3, 2, false, 900)
	};

	AllocationResult result = WorkforceAllocator::allocate(pool, areas, businesses,
														   rules, needs);

	// Dwarves are 10% of the population but 18% of the mining slots.
	REQUIRE(assignedFor(result, dwarf, 6) == 18);
	REQUIRE(assignedFor(result, human, 6) == 82);
}



