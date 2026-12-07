#include <catch2/catch_test_macros.hpp>

#include <QJsonArray>
#include <QSharedPointer>

#include "PointerRole.hpp"
#include "Table/AgeGroupTable.hpp"
#include "Table/AreaTable.hpp"
#include "Table/CountryTable.hpp"
#include "Table/OccupationTable.hpp"
#include "Table/PopDistributionTable.hpp"
#include "Table/PopTable.hpp"
#include "Table/RaceTable.hpp"
#include "Table/RegionTable.hpp"
#include "Table/ReligionTable.hpp"
#include "TestHelpers.hpp"

TEST_CASE("AgeGroupTable edits, resolves and serialises rows", "[table][agegroup]")
{
	AgeGroupTable table;
	REQUIRE(table.rowCount() == 1);
	REQUIRE(table.columnCount() == 1);

	REQUIRE(table.setData(table.index(0, 0), QStringLiteral("Child"), Qt::EditRole));
	REQUIRE(table.rowCount() == 2);

	auto first = table.resolve(1);
	REQUIRE(first);
	REQUIRE(first->getAgeGroupName() == QStringLiteral("Child"));
	REQUIRE(table.data(table.index(0, 0), Qt::DisplayRole).toString() == QStringLiteral("Child"));
	REQUIRE(table.data(table.index(0, 0), MH::PointerRole).value<QSharedPointer<AgeGroup>>() == first);

	REQUIRE(table.setData(table.index(0, 0), QStringLiteral("Adult"), Qt::EditRole));
	REQUIRE(first->getAgeGroupName() == QStringLiteral("Adult"));

	QJsonArray saved = table.saveToJSON();
	REQUIRE(saved.size() == 1);

	AgeGroupTable restored;
	restored.loadFromJSON(saved);
	REQUIRE(restored.rowCount() == 2);
	REQUIRE(restored.resolve(1));
	REQUIRE(restored.resolve(1)->getAgeGroupName() == QStringLiteral("Adult"));

	// Assigning an empty name to an existing row removes it.
	REQUIRE(table.setData(table.index(0, 0), QString(), Qt::EditRole));
	REQUIRE(table.rowCount() == 1);
}

TEST_CASE("AgeGroupTable inserts, consolidates and clears", "[table][agegroup]")
{
	AgeGroupTable table;
	REQUIRE(table.insertRows(0, 2));
	REQUIRE(table.rowCount() == 3);
	REQUIRE(table.resolve(1));
	REQUIRE(table.resolve(2));

	// Give the second entry a non-contiguous id and consolidate it back.
	table.resolve(2)->setAgeGroupID(42);
	table.consolidate();
	REQUIRE(table.resolve(2));
	REQUIRE_FALSE(table.resolve(42));

	bool cleared = false;
	QObject::connect(&table, &AgeGroupTable::removingAllAgeGroups, [&cleared]() { cleared = true; });
	table.clear();
	REQUIRE(cleared);
	REQUIRE(table.rowCount() == 1);
}

TEST_CASE("CountryTable adds, resolves and round-trips rows", "[table][country]")
{
	CountryTable table;
	REQUIRE(table.columnCount() == 1);
	REQUIRE(table.setData(table.index(0, 0), QStringLiteral("Hungary"), Qt::EditRole));
	REQUIRE(table.rowCount() == 2);

	auto country = table.resolve(1);
	REQUIRE(country);
	REQUIRE(country->getCountryName() == QStringLiteral("Hungary"));
	REQUIRE(table.data(table.index(0, 0), Qt::DisplayRole).toString() == QStringLiteral("Hungary"));

	CountryTable restored;
	restored.loadFromJSON(table.saveToJSON());
	REQUIRE(restored.rowCount() == 2);
	REQUIRE(restored.resolve(1));
	REQUIRE(restored.resolve(1)->getCountryName() == QStringLiteral("Hungary"));
}

TEST_CASE("RaceTable stores both names and round-trips rows", "[table][race]")
{
	RaceTable table;
	REQUIRE(table.columnCount() == 2);
	REQUIRE(table.setData(table.index(0, 0), QStringLiteral("Human"), Qt::EditRole));

	auto race = table.resolve(1);
	REQUIRE(race);
	REQUIRE(race->getRaceName() == QStringLiteral("Human"));

	// The Hungarian name is not edited through the model, only stored.
	race->setRaceName_hun(QStringLiteral("Ember"));
	REQUIRE(table.data(table.index(0, 1), Qt::DisplayRole).toString() == QStringLiteral("Ember"));

	RaceTable restored;
	restored.loadFromJSON(table.saveToJSON());
	REQUIRE(restored.resolve(1));
	REQUIRE(restored.resolve(1)->getRaceName() == QStringLiteral("Human"));
	REQUIRE(restored.resolve(1)->getRaceName_hun() == QStringLiteral("Ember"));
}

TEST_CASE("ReligionTable adds, removes and round-trips rows", "[table][religion]")
{
	ReligionTable table;
	REQUIRE(table.columnCount() == 1);
	REQUIRE(table.setData(table.index(0, 0), QStringLiteral("Folk"), Qt::EditRole));
	REQUIRE(table.resolve(1));
	REQUIRE(table.data(table.index(0, 0), Qt::DisplayRole).toString() == QStringLiteral("Folk"));

	ReligionTable restored;
	restored.loadFromJSON(table.saveToJSON());
	REQUIRE(restored.resolve(1));
	REQUIRE(restored.resolve(1)->getReligionName() == QStringLiteral("Folk"));

	bool removed = false;
	QObject::connect(&table, &ReligionTable::removingReligion,
					 [&removed](ReligionTable::Pointer) { removed = true; });
	REQUIRE(table.removeRows(0, 1));
	REQUIRE(removed);
	REQUIRE(table.rowCount() == 1);
}

TEST_CASE("OccupationTable adds and round-trips rows", "[table][occupation]")
{
	OccupationTable table;
	REQUIRE(table.columnCount() == 1);
	REQUIRE(table.setData(table.index(0, 0), QStringLiteral("Smith"), Qt::EditRole));
	REQUIRE(table.resolve(1));
	REQUIRE(table.data(table.index(0, 0), Qt::DisplayRole).toString() == QStringLiteral("Smith"));

	OccupationTable restored;
	restored.loadFromJSON(table.saveToJSON());
	REQUIRE(restored.resolve(1));
	REQUIRE(restored.resolve(1)->getOccupationName() == QStringLiteral("Smith"));
}

TEST_CASE("RegionTable links regions to countries", "[table][region]")
{
	auto country = QSharedPointer<Country>(new Country(1));
	country->setCountryName(QStringLiteral("Hungary"));

	MapResolver<Country> countries;
	countries.add(1, country);

	RegionTable table;
	REQUIRE(table.columnCount() == 2);
	REQUIRE(table.setData(table.index(0, 0), QStringLiteral("Great Plain"), Qt::EditRole));

	auto region = table.resolve(1);
	REQUIRE(region);
	REQUIRE(table.setData(table.index(0, 1), QVariant::fromValue(country), Qt::EditRole));
	REQUIRE(region->getCountry() == country);
	REQUIRE(table.data(table.index(0, 1), Qt::DisplayRole).toString() == QStringLiteral("Hungary"));

	RegionTable restored;
	restored.loadFromJSON(table.saveToJSON(), countries);
	REQUIRE(restored.resolve(1));
	REQUIRE(restored.resolve(1)->getCountry() == country);

	// Removing the referenced country removes the region as well.
	table.onCountryRemoved(country);
	REQUIRE(table.rowCount() == 1);
}

TEST_CASE("AreaTable links areas to regions and stores the rural flag", "[table][area]")
{
	auto region = QSharedPointer<Region>(new Region(1));
	region->setRegionName(QStringLiteral("Great Plain"));

	MapResolver<Region> regions;
	regions.add(1, region);

	AreaTable table;
	REQUIRE(table.columnCount() == 3);
	REQUIRE(table.setData(table.index(0, 0), QStringLiteral("Szeged"), Qt::EditRole));

	auto area = table.resolve(1);
	REQUIRE(area);

	REQUIRE(table.setData(table.index(0, 1), true, Qt::EditRole));
	REQUIRE(area->getRural());

	REQUIRE(table.setData(table.index(0, 2), QVariant::fromValue(region), Qt::EditRole));
	REQUIRE(area->getRegion() == region);
	REQUIRE(table.data(table.index(0, 2), Qt::DisplayRole).toString() == QStringLiteral("Great Plain"));

	AreaTable restored;
	restored.loadFromJSON(table.saveToJSON(), regions);
	REQUIRE(restored.resolve(1));
	REQUIRE(restored.resolve(1)->getRural());
	REQUIRE(restored.resolve(1)->getRegion() == region);

	// Removing the referenced region removes the area as well.
	table.onRegionRemoved(region);
	REQUIRE(table.rowCount() == 1);
}

TEST_CASE("PopTable merges identical pops and round-trips them", "[table][pop]")
{
	auto area = QSharedPointer<Area>(new Area(1));
	area->setAreaName(QStringLiteral("Plain"));
	auto race = QSharedPointer<Race>(new Race(1));
	race->setRaceName(QStringLiteral("Human"));
	auto religion = QSharedPointer<Religion>(new Religion(1));
	religion->setReligionName(QStringLiteral("Folk"));
	auto occupation = QSharedPointer<Occupation>(new Occupation(1));
	occupation->setOccupationName(QStringLiteral("Farmer"));
	auto agegroup = QSharedPointer<AgeGroup>(new AgeGroup(1));
	agegroup->setAgeGroupName(QStringLiteral("Adult"));

	PopTable table;
	REQUIRE_FALSE(table.insertPop(0, area, race, religion, occupation, agegroup, false));
	REQUIRE(table.insertPop(100, area, race, religion, occupation, agegroup, false));
	REQUIRE(table.insertPop(50, area, race, religion, occupation, agegroup, false));

	// Same area/religion/occupation/agegroup/gender is merged into one row.
	REQUIRE(table.rowCount() == 2);
	auto pop = table.resolve(1);
	REQUIRE(pop);
	REQUIRE(pop->getQuantity() == 150);

	REQUIRE(table.insertPop(10, area, race, religion, occupation, agegroup, true));
	REQUIRE(table.rowCount() == 3);

	QJsonArray saved = table.saveToJSON();
	REQUIRE(saved.size() == 2);

	MapResolver<Area> areas;
	areas.add(1, area);
	MapResolver<Race> races;
	races.add(1, race);
	MapResolver<Religion> religions;
	religions.add(1, religion);
	MapResolver<Occupation> occupations;
	occupations.add(1, occupation);
	MapResolver<AgeGroup> ageGroups;
	ageGroups.add(1, agegroup);

	PopTable restored;
	restored.loadFromJSON(saved, areas, races, religions, occupations, ageGroups);
	REQUIRE(restored.rowCount() == 3);

	auto restoredPop = restored.resolve(1);
	REQUIRE(restoredPop);
	REQUIRE(restoredPop->getQuantity() == 150);
	REQUIRE(restoredPop->getArea() == area);
	REQUIRE(restoredPop->getRace() == race);
	REQUIRE(restoredPop->getReligion() == religion);
	REQUIRE(restoredPop->getOccupation() == occupation);
	REQUIRE(restoredPop->getAgegroup() == agegroup);
	REQUIRE_FALSE(restoredPop->getFemale());
}

TEST_CASE("PopTable consolidates and reacts to removed entities", "[table][pop]")
{
	auto area = QSharedPointer<Area>(new Area(1));
	auto race = QSharedPointer<Race>(new Race(1));
	auto religion = QSharedPointer<Religion>(new Religion(1));
	auto occupation = QSharedPointer<Occupation>(new Occupation(1));
	auto agegroup = QSharedPointer<AgeGroup>(new AgeGroup(1));

	PopTable table;
	REQUIRE(table.insertPop(10, area, race, religion, occupation, agegroup, false));
	REQUIRE(table.insertPop(20, area, race, religion, occupation, agegroup, true));
	REQUIRE(table.rowCount() == 3);

	// Zero out the second row and consolidate it away.
	auto second = table.resolve(2);
	REQUIRE(second);
	second->setQuantity(0);
	table.consolidate();
	REQUIRE(table.rowCount() == 2);
	REQUIRE(table.resolve(1));
	REQUIRE_FALSE(table.resolve(2));

	REQUIRE(table.insertPop(5, area, race, religion, occupation, agegroup, false));
	table.onAreaRemoved(area);
	REQUIRE(table.rowCount() == 1);

	REQUIRE(table.insertPop(5, area, race, religion, occupation, agegroup, false));
	table.onRaceRemoved(race);
	REQUIRE(table.rowCount() == 1);

	REQUIRE(table.insertPop(5, area, race, religion, occupation, agegroup, false));
	table.onReligionRemoved(religion);
	REQUIRE(table.rowCount() == 1);

	REQUIRE(table.insertPop(5, area, race, religion, occupation, agegroup, false));
	table.onOccupationRemoved(occupation);
	REQUIRE(table.rowCount() == 1);

	REQUIRE(table.insertPop(5, area, race, religion, occupation, agegroup, false));
	table.onAgeGroupRemoved(agegroup);
	REQUIRE(table.rowCount() == 1);

	REQUIRE(table.insertPop(5, area, race, religion, occupation, agegroup, false));
	table.removeAllPops();
	REQUIRE(table.rowCount() == 1);
}

TEST_CASE("PopDistributionTable converts percentages to gender distributions", "[table][distribution]")
{
	AgeGroupTable groups;
	REQUIRE(groups.setData(groups.index(0, 0), QStringLiteral("Young"), Qt::EditRole));
	REQUIRE(groups.setData(groups.index(1, 0), QStringLiteral("Old"), Qt::EditRole));

	PopDistributionTable table(groups);
	REQUIRE(table.rowCount() == 2);
	REQUIRE(table.columnCount() == 2);
	REQUIRE(table.headerData(0, Qt::Horizontal, Qt::DisplayRole).toString() == QStringLiteral("Male"));
	REQUIRE(table.headerData(1, Qt::Horizontal, Qt::DisplayRole).toString() == QStringLiteral("Female"));
	REQUIRE(table.headerData(0, Qt::Vertical, Qt::DisplayRole).toString() == QStringLiteral("Young"));

	REQUIRE(table.setData(table.index(0, 0), 50.0, Qt::EditRole));
	REQUIRE(table.setData(table.index(0, 1), 50.0, Qt::EditRole));
	REQUIRE(table.data(table.index(0, 0), Qt::DisplayRole).toDouble() == 50.0);
	REQUIRE(table.data(table.index(0, 1), Qt::DisplayRole).toDouble() == 50.0);

	PopDistributionTable::DistributionList distributions = table.toDistributions(100);
	REQUIRE(distributions.size() == 2);
	REQUIRE(distributions[0].first == groups.resolve(1));
	REQUIRE(distributions[0].second.first == 50);
	REQUIRE(distributions[0].second.second == 50);
	REQUIRE(distributions[1].second.first == 0);
	REQUIRE(distributions[1].second.second == 0);
}





