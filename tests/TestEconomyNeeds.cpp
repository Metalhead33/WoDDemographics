#include <catch2/catch_test_macros.hpp>

#include "Economy/NeedType.hpp"
#include "TestEconomyCommon.hpp"

using namespace Economy;

TEST_CASE("Need partition values follow the configured partition kind", "[economy][needs]")
{
	auto farmer = TestWorld::makeOccupation(3, QStringLiteral("Farmer"));
	const PopGroupKey femaleHuman{12, 6, 3, 2, true};
	const PopGroupKey maleHuman{12, 6, 3, 2, false};

	NeedType none(1, QStringLiteral("Food"), PartitionKind::None, farmer, 10.0, 1.0);
	REQUIRE(none.partitionValueFor(femaleHuman) == 0);

	NeedType religion(2, QStringLiteral("Religion"), PartitionKind::Religion, farmer, 10.0, 1.0);
	REQUIRE(religion.partitionValueFor(femaleHuman) == 3);

	NeedType race(3, QStringLiteral("Race"), PartitionKind::Race, farmer, 10.0, 1.0);
	REQUIRE(race.partitionValueFor(femaleHuman) == 6);

	NeedType age(4, QStringLiteral("Age"), PartitionKind::AgeGroup, farmer, 10.0, 1.0);
	REQUIRE(age.partitionValueFor(femaleHuman) == 2);

	NeedType gender(5, QStringLiteral("Gender"), PartitionKind::Gender, farmer, 10.0, 1.0);
	REQUIRE(gender.partitionValueFor(femaleHuman) == 2);
	REQUIRE(gender.partitionValueFor(maleHuman) == 1);
}

TEST_CASE("ServiceMatrix defaults to uniform and supports hard zeros", "[economy][needs]")
{
	ServiceMatrix matrix;
	REQUIRE_FALSE(matrix.hasRow(0));
	REQUIRE(matrix.weight(0, 0) == kWeightScale);
	REQUIRE(matrix.weight(0, 1) == kWeightScale);
	REQUIRE(matrix.rowTotal(0, 2) == 2 * kWeightScale);

	matrix.setRow(3, {0, kWeightScale});
	REQUIRE(matrix.hasRow(3));
	REQUIRE(matrix.weight(3, 0) == 0);
	REQUIRE(matrix.weight(3, 1) == kWeightScale);
	REQUIRE(matrix.rowTotal(3, 2) == kWeightScale);

	const QJsonObject json = matrix.toJson();
	const ServiceMatrix restored = ServiceMatrix::fromJson(json);
	REQUIRE(restored.hasRow(3));
	REQUIRE(restored.weight(3, 0) == 0);
	REQUIRE(restored.weight(3, 1) == kWeightScale);
	REQUIRE(restored.toJson() == json);
}

TEST_CASE("NeedType quantises capacities and round-trips", "[economy][needs]")
{
	auto clergyman = TestWorld::makeOccupation(12, QStringLiteral("Clergyman"));

	NeedType need(2, QStringLiteral("Religion"), PartitionKind::Religion,
				  clergyman, 200.0, 0.5);
	need.addProviderProfile(TestWorld::makeProfile(0, 3));
	need.addProviderProfile(TestWorld::makeProfile(0, 13));
	need.getMatrix().setRow(3, {kWeightScale, 0});
	need.getMatrix().setRow(13, {0, kWeightScale});
	need.setOccupationMultipliers({{3, 1.5}});

	REQUIRE(need.capacityPerWorkerScaled() == scaleWeight(200.0));
	REQUIRE(need.perCapitaDemandScaled() == scaleWeight(0.5));
	REQUIRE(need.occupationMultiplierScaled(3) == scaleWeight(1.5));
	REQUIRE(need.occupationMultiplierScaled(99) == kWeightScale);

	const QJsonObject json = need.toJson();
	auto restored = NeedType::fromJson(json);
	REQUIRE(restored);
	REQUIRE(restored->getNeedId() == 2);
	REQUIRE(restored->getName() == QStringLiteral("Religion"));
	REQUIRE(restored->getPartitionBy() == PartitionKind::Religion);
	REQUIRE(restored->getServiceOccupation());
	REQUIRE(restored->getServiceOccupation()->getOccupationID() == 12);
	REQUIRE(restored->getProviderProfiles().size() == 2);
	REQUIRE(restored->getMatrix().weight(3, 0) == kWeightScale);
	REQUIRE(restored->getMatrix().weight(3, 1) == 0);
	REQUIRE(restored->getMatrix().weight(13, 1) == kWeightScale);
	REQUIRE(restored->toJson() == json);
}

TEST_CASE("NeedRegistry round-trips", "[economy][needs]")
{
	auto farmer = TestWorld::makeOccupation(3);
	auto clergyman = TestWorld::makeOccupation(12);

	NeedRegistry registry;
	registry.addNeed(QSharedPointer<NeedType>(
		new NeedType(1, QStringLiteral("Food"), PartitionKind::None, farmer, 10.0, 1.0)));
	registry.addNeed(QSharedPointer<NeedType>(
		new NeedType(2, QStringLiteral("Religion"), PartitionKind::Religion, clergyman, 100.0, 1.0)));

	REQUIRE(registry.allNeeds().size() == 2);
	REQUIRE(registry.getNeed(1));
	REQUIRE(registry.getNeed(2));
	REQUIRE_FALSE(registry.getNeed(3));

	const QJsonArray saved = registry.saveToJson();
	REQUIRE(saved.size() == 2);

	NeedRegistry restored;
	restored.loadFromJson(saved);
	REQUIRE(restored.getNeed(1));
	REQUIRE(restored.getNeed(2));
	REQUIRE(restored.toJson() == registry.toJson());
}
