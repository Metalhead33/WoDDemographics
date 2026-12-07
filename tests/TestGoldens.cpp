#include <catch2/catch_test_macros.hpp>

#include <QByteArray>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "Table/AgeGroupTable.hpp"
#include "Table/AreaTable.hpp"
#include "Table/CountryTable.hpp"
#include "Table/OccupationTable.hpp"
#include "Table/PopTable.hpp"
#include "Table/RaceTable.hpp"
#include "Table/RegionTable.hpp"
#include "Table/ReligionTable.hpp"

namespace
{

QJsonDocument loadJsonResource(const QString& path)
{
	QFile file(path);
	REQUIRE(file.open(QIODevice::ReadOnly));

	const QByteArray data = file.readAll();
	QJsonParseError error{};
	const QJsonDocument document = QJsonDocument::fromJson(data, &error);
	REQUIRE(error.error == QJsonParseError::NoError);
	return document;
}

QJsonObject loadJsonObjectResource(const QString& path)
{
	return loadJsonResource(path).object();
}

QJsonArray goldenArray(const QString& path, const QString& key)
{
	const QJsonObject root = loadJsonObjectResource(path);
	REQUIRE(root.contains(key));
	REQUIRE(root[key].isArray());
	return root[key].toArray();
}

// The model serialisers always emit every declared field. A few golden entries
// omit an optional string field, so default it to the empty string to compare
// against the model's canonical output.
QJsonArray withDefaultedStringKey(QJsonArray array, const QString& key)
{
	for (int i = 0; i < array.size(); ++i) {
		QJsonObject object = array[i].toObject();
		if (!object.contains(key)) {
			object.insert(key, QString());
			array[i] = object;
		}
	}
	return array;
}

// The complete golden world, loaded in dependency order so that every
// resolver is populated before the objects that reference it.
struct GoldenWorld
{
	CountryTable countries;
	RegionTable regions;
	AreaTable areas;
	RaceTable races;
	ReligionTable religions;
	AgeGroupTable agegroups;
	OccupationTable occupations;
	PopTable pops;

	void loadFromStandaloneFiles()
	{
		countries.loadFromJSON(goldenArray(QStringLiteral(":/goldens/countries.json"), QStringLiteral("countries")));
		regions.loadFromJSON(goldenArray(QStringLiteral(":/goldens/regions.json"), QStringLiteral("regions")), countries);
		areas.loadFromJSON(goldenArray(QStringLiteral(":/goldens/areas.json"), QStringLiteral("areas")), regions);
		races.loadFromJSON(goldenArray(QStringLiteral(":/goldens/races.json"), QStringLiteral("races")));
		religions.loadFromJSON(goldenArray(QStringLiteral(":/goldens/religions.json"), QStringLiteral("religions")));
		agegroups.loadFromJSON(goldenArray(QStringLiteral(":/goldens/agegroups.json"), QStringLiteral("agegroups")));
		occupations.loadFromJSON(goldenArray(QStringLiteral(":/goldens/occupations.json"), QStringLiteral("occupations")));
		pops.loadFromJSON(goldenArray(QStringLiteral(":/goldens/pops.json"), QStringLiteral("pops")),
						  areas, races, religions, occupations, agegroups);
	}
};

} // namespace

TEST_CASE("The per-type golden files load into the core model", "[golden]")
{
	GoldenWorld world;
	world.loadFromStandaloneFiles();

	REQUIRE(world.countries.rowCount() == 16 + 1);
	REQUIRE(world.regions.rowCount() == 28 + 1);
	REQUIRE(world.areas.rowCount() == 54 + 1);
	REQUIRE(world.races.rowCount() == 25 + 1);
	REQUIRE(world.religions.rowCount() == 28 + 1);
	REQUIRE(world.agegroups.rowCount() == 3 + 1);
	REQUIRE(world.occupations.rowCount() == 16 + 1);
	REQUIRE(world.pops.rowCount() == 182 + 1);

	// Every pop in the golden data must resolve all of its foreign keys.
	const QJsonArray pops = goldenArray(QStringLiteral(":/goldens/pops.json"), QStringLiteral("pops"));
	for (const QJsonValue value : pops) {
		const QJsonObject popJson = value.toObject();
		const int id = popJson[QStringLiteral("popId")].toInt();
		REQUIRE(id > 0);

		auto pop = world.pops.resolve(id);
		REQUIRE(pop);
		REQUIRE(pop->getArea());
		REQUIRE(pop->getRace());
		REQUIRE(pop->getReligion());
		REQUIRE(pop->getOccupation());
		REQUIRE(pop->getAgegroup());
	}
}

TEST_CASE("The per-type golden files round-trip exactly", "[golden]")
{
	GoldenWorld world;
	world.loadFromStandaloneFiles();

	REQUIRE(world.countries.rowCount() == 16 + 1);
	REQUIRE(world.regions.rowCount() == 28 + 1);
	REQUIRE(world.areas.rowCount() == 54 + 1);
	REQUIRE(world.races.rowCount() == 25 + 1);
	REQUIRE(world.religions.rowCount() == 28 + 1);
	REQUIRE(world.agegroups.rowCount() == 3 + 1);
	REQUIRE(world.occupations.rowCount() == 16 + 1);
	REQUIRE(world.pops.rowCount() == 182 + 1);

	REQUIRE(world.countries.saveToJSON() == goldenArray(QStringLiteral(":/goldens/countries.json"), QStringLiteral("countries")));
	REQUIRE(world.regions.saveToJSON() == goldenArray(QStringLiteral(":/goldens/regions.json"), QStringLiteral("regions")));
	REQUIRE(world.areas.saveToJSON() == goldenArray(QStringLiteral(":/goldens/areas.json"), QStringLiteral("areas")));
	// races.json omits raceName_hun for the three proper-noun races; the model
	// writes an empty string for them, which is the canonical serialisation.
	const QJsonArray expectedRaces = withDefaultedStringKey(
		goldenArray(QStringLiteral(":/goldens/races.json"), QStringLiteral("races")),
		QStringLiteral("raceName_hun"));
	REQUIRE(world.races.saveToJSON() == expectedRaces);
	REQUIRE(world.religions.saveToJSON() == goldenArray(QStringLiteral(":/goldens/religions.json"), QStringLiteral("religions")));
	REQUIRE(world.agegroups.saveToJSON() == goldenArray(QStringLiteral(":/goldens/agegroups.json"), QStringLiteral("agegroups")));
	REQUIRE(world.occupations.saveToJSON() == goldenArray(QStringLiteral(":/goldens/occupations.json"), QStringLiteral("occupations")));
	REQUIRE(world.pops.saveToJSON() == goldenArray(QStringLiteral(":/goldens/pops.json"), QStringLiteral("pops")));
}


