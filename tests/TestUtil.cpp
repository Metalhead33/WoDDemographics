#include <catch2/catch_test_macros.hpp>

#include <QJsonObject>

#include "Data/AgeGroup.hpp"
#include "Data/Race.hpp"
#include "Util.hpp"

TEST_CASE("Util::saveToJSON reflects Q_PROPERTY values", "[util]")
{
	AgeGroup group(7);
	group.setAgeGroupName(QStringLiteral("Senior"));

	QJsonObject json;
	Util::saveToJSON(group, json);

	REQUIRE(json.contains(QStringLiteral("agegrpID")));
	REQUIRE(json.contains(QStringLiteral("agegrpName")));
	REQUIRE(json[QStringLiteral("agegrpID")].toInt() == 7);
	REQUIRE(json[QStringLiteral("agegrpName")].toString() == QStringLiteral("Senior"));
}

TEST_CASE("Util::loadFromJSON applies Q_PROPERTY values", "[util]")
{
	QJsonObject json;
	json[QStringLiteral("agegrpID")] = 3;
	json[QStringLiteral("agegrpName")] = QStringLiteral("Child");

	AgeGroup group;
	Util::loadFromJSON(group, json);

	REQUIRE(group.getAgeGroupID() == 3);
	REQUIRE(group.getAgeGroupName() == QStringLiteral("Child"));
}

TEST_CASE("Util round-trips a QObject through JSON", "[util]")
{
	Race race(2);
	race.setRaceName(QStringLiteral("Human"));
	race.setRaceName_hun(QStringLiteral("Ember"));

	QJsonObject json;
	Util::saveToJSON(race, json);

	Race restored;
	Util::loadFromJSON(restored, json);

	REQUIRE(restored.getRaceID() == 2);
	REQUIRE(restored.getRaceName() == QStringLiteral("Human"));
	REQUIRE(restored.getRaceName_hun() == QStringLiteral("Ember"));
}
