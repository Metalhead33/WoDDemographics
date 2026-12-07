#include <catch2/catch_test_macros.hpp>

#include <QJsonObject>
#include <QSharedPointer>

#include "Data/AgeGroup.hpp"
#include "Data/Area.hpp"
#include "Data/Country.hpp"
#include "Data/Occupation.hpp"
#include "Data/Pop.hpp"
#include "Data/Race.hpp"
#include "Data/Region.hpp"
#include "Data/Religion.hpp"
#include "TestHelpers.hpp"

TEST_CASE("AgeGroup round-trips through JSON", "[data][agegroup]")
{
	AgeGroup group(4);
	group.setAgeGroupName(QStringLiteral("Teenager"));

	QJsonObject json;
	group.saveToJson(json);

	REQUIRE(json[QStringLiteral("agegrpID")].toInt() == 4);
	REQUIRE(json[QStringLiteral("agegrpName")].toString() == QStringLiteral("Teenager"));

	AgeGroup restored;
	restored.loadFromJson(json);
	REQUIRE(restored.getAgeGroupID() == 4);
	REQUIRE(restored.getAgeGroupName() == QStringLiteral("Teenager"));

	AgeGroup fromJson(json);
	REQUIRE(fromJson.getAgeGroupID() == 4);
	REQUIRE(fromJson.getAgeGroupName() == QStringLiteral("Teenager"));
}

TEST_CASE("Religion round-trips through JSON", "[data][religion]")
{
	Religion religion(2);
	religion.setReligionName(QStringLiteral("Folk"));

	QJsonObject json = religion.saveToJson();
	REQUIRE(json[QStringLiteral("religionID")].toInt() == 2);
	REQUIRE(json[QStringLiteral("religionName")].toString() == QStringLiteral("Folk"));

	Religion restored;
	restored.loadFromJson(json);
	REQUIRE(restored.getReligionID() == 2);
	REQUIRE(restored.getReligionName() == QStringLiteral("Folk"));
}

TEST_CASE("Occupation round-trips through JSON", "[data][occupation]")
{
	Occupation occupation(3);
	occupation.setOccupationName(QStringLiteral("Smith"));

	QJsonObject json = occupation.saveToJson();
	REQUIRE(json[QStringLiteral("occupationID")].toInt() == 3);
	REQUIRE(json[QStringLiteral("occupationName")].toString() == QStringLiteral("Smith"));

	Occupation restored;
	restored.loadFromJson(json);
	REQUIRE(restored.getOccupationID() == 3);
	REQUIRE(restored.getOccupationName() == QStringLiteral("Smith"));
}

TEST_CASE("Country round-trips through JSON", "[data][country]")
{
	Country country(1);
	country.setCountryName(QStringLiteral("Hungary"));

	QJsonObject json = country.saveToJson();
	REQUIRE(json[QStringLiteral("countryID")].toInt() == 1);
	REQUIRE(json[QStringLiteral("countryName")].toString() == QStringLiteral("Hungary"));

	Country restored;
	restored.loadFromJson(json);
	REQUIRE(restored.getCountryID() == 1);
	REQUIRE(restored.getCountryName() == QStringLiteral("Hungary"));
}

TEST_CASE("Race keeps both the English and Hungarian names", "[data][race]")
{
	Race race(5);
	race.setRaceName(QStringLiteral("Human"));
	race.setRaceName_hun(QStringLiteral("Ember"));

	QJsonObject json = race.saveToJson();
	REQUIRE(json[QStringLiteral("raceID")].toInt() == 5);
	REQUIRE(json[QStringLiteral("raceName")].toString() == QStringLiteral("Human"));
	REQUIRE(json[QStringLiteral("raceName_hun")].toString() == QStringLiteral("Ember"));

	Race restored;
	restored.loadFromJson(json);
	REQUIRE(restored.getRaceID() == 5);
	REQUIRE(restored.getRaceName() == QStringLiteral("Human"));
	REQUIRE(restored.getRaceName_hun() == QStringLiteral("Ember"));
}

TEST_CASE("Region resolves its country and serialises the foreign key", "[data][region]")
{
	auto country = QSharedPointer<Country>(new Country(7));
	country->setCountryName(QStringLiteral("Hungary"));

	MapResolver<Country> countries;
	countries.add(7, country);

	QJsonObject json;
	json[QStringLiteral("regionID")] = 3;
	json[QStringLiteral("regionName")] = QStringLiteral("Great Plain");
	json[QStringLiteral("countryID")] = 7;

	Region region(json, countries);
	REQUIRE(region.getRegionID() == 3);
	REQUIRE(region.getRegionName() == QStringLiteral("Great Plain"));
	REQUIRE(region.getCountry() == country);
	REQUIRE(region.getCountryID() == 7);

	QJsonObject saved;
	region.saveToJson(saved);
	REQUIRE(saved[QStringLiteral("regionID")].toInt() == 3);
	REQUIRE(saved[QStringLiteral("regionName")].toString() == QStringLiteral("Great Plain"));
	REQUIRE(saved[QStringLiteral("countryID")].toInt() == 7);
}

TEST_CASE("Area resolves its region and reports its rural flag", "[data][area]")
{
	auto region = QSharedPointer<Region>(new Region(3));
	region->setRegionName(QStringLiteral("Great Plain"));

	MapResolver<Region> regions;
	regions.add(3, region);

	QJsonObject json;
	json[QStringLiteral("areaID")] = 5;
	json[QStringLiteral("areaName")] = QStringLiteral("Szeged");
	json[QStringLiteral("regionID")] = 3;
	json[QStringLiteral("rural")] = false;

	Area area(json, regions);
	REQUIRE(area.getAreaID() == 5);
	REQUIRE(area.getAreaName() == QStringLiteral("Szeged"));
	REQUIRE(area.getRegion() == region);
	REQUIRE(area.getRegionID() == 3);
	REQUIRE_FALSE(area.getRural());

	area.setRural(true);
	REQUIRE(area.getRural());

	QJsonObject saved;
	area.saveToJson(saved);
	REQUIRE(saved[QStringLiteral("areaID")].toInt() == 5);
	REQUIRE(saved[QStringLiteral("regionID")].toInt() == 3);
	REQUIRE(saved[QStringLiteral("rural")].toBool());
}

TEST_CASE("Pop splitOff moves quantity into a new copy", "[data][pop]")
{
	auto religion = QSharedPointer<Religion>(new Religion(1));
	auto occupation = QSharedPointer<Occupation>(new Occupation(1));
	auto race = QSharedPointer<Race>(new Race(1));
	auto agegroup = QSharedPointer<AgeGroup>(new AgeGroup(1));

	Pop pop(1, 100, QSharedPointer<Area>(), race, religion, occupation, agegroup, false);

	Pop part = pop.splitOff(30);
	REQUIRE(pop.getQuantity() == 70);
	REQUIRE(part.getQuantity() == 30);
	REQUIRE(part.getPopId() == 1);
	REQUIRE(part.getRace() == race);
	REQUIRE(part.getAgegroup() == agegroup);

	Pop rest = pop.splitOff(1000);
	REQUIRE(pop.getQuantity() == 0);
	REQUIRE(rest.getQuantity() == 70);
}
