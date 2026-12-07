#include <catch2/catch_test_macros.hpp>

#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QSharedPointer>

#include "Economy/JobOffer.hpp"
#include "Economy/NeedType.hpp"
#include "Economy/WorkforceAllocator.hpp"
#include "PointerRole.hpp"
#include "Table/AgeGroupTable.hpp"
#include "Table/AreaTable.hpp"
#include "Table/CountryTable.hpp"
#include "Table/OccupationTable.hpp"
#include "Table/PopTable.hpp"
#include "Table/RaceTable.hpp"
#include "Table/RegionTable.hpp"
#include "Table/ReligionTable.hpp"

namespace {

QJsonObject loadJsonObject(const QString& path)
{
	QFile file(path);
	REQUIRE(file.open(QIODevice::ReadOnly));
	QJsonParseError error{};
	const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
	REQUIRE(error.error == QJsonParseError::NoError);
	REQUIRE(document.isObject());
	return document.object();
}

QJsonArray loadJsonArray(const QString& path, const QString& key)
{
	const QJsonObject root = loadJsonObject(path);
	REQUIRE(root.contains(key));
	REQUIRE(root[key].isArray());
	return root[key].toArray();
}

qint64 assignedForOccupation(const Economy::AllocationResult& result, int occupationId)
{
	qint64 total = 0;
	for (const Economy::Assignment& assignment : result.assignments) {
		if (assignment.occupationId == occupationId) total += assignment.quantity;
	}
	return total;
}

struct WodRun
{
	Economy::AllocationResult result;
	QMap<Economy::PopGroupKey, qint64> initialPool;
};

WodRun runWodScenario()
{
	CountryTable countries;
	RegionTable regions;
	AreaTable areas;
	RaceTable races;
	ReligionTable religions;
	AgeGroupTable ageGroups;
	OccupationTable occupations;
	PopTable pops;

	countries.loadFromJSON(loadJsonArray(QStringLiteral(":/goldens/countries.json"),
										 QStringLiteral("countries")));
	regions.loadFromJSON(loadJsonArray(QStringLiteral(":/goldens/regions.json"),
									   QStringLiteral("regions")), countries);
	areas.loadFromJSON(loadJsonArray(QStringLiteral(":/goldens/areas.json"),
									 QStringLiteral("areas")), regions);
	races.loadFromJSON(loadJsonArray(QStringLiteral(":/goldens/races.json"),
									 QStringLiteral("races")));
	religions.loadFromJSON(loadJsonArray(QStringLiteral(":/goldens/religions.json"),
										 QStringLiteral("religions")));
	ageGroups.loadFromJSON(loadJsonArray(QStringLiteral(":/goldens/agegroups.json"),
										 QStringLiteral("agegroups")));
	occupations.loadFromJSON(loadJsonArray(QStringLiteral(":/goldens/occupations.json"),
										   QStringLiteral("occupations")));
	pops.loadFromJSON(loadJsonArray(QStringLiteral(":/goldens/pops.json"),
									QStringLiteral("pops")),
					  areas, races, religions, occupations, ageGroups);

	WodRun run;
	for (int row = 0; row < pops.rowCount(); ++row) {
		const QVariant value = pops.data(pops.index(row, 0), MH::PointerRole);
		auto pop = value.value<QSharedPointer<Pop>>();
		if (!pop) continue;
		// The goldens contain explicit zero-quantity rows; the allocator treats
		// non-positive groups as absent, so the conservation baseline does too.
		if (pop->getQuantity() <= 0) continue;
		Economy::PopGroupKey key{pop->getAreaID(), pop->getRaceId(),
								 pop->getReligionID(), pop->getAgegroupID(),
								 pop->getFemale()};
		run.initialPool[key] += pop->getQuantity();
	}

	const QJsonObject scenario = loadJsonObject(QStringLiteral(":/goldens/economy_wod.json"));
	Economy::NeedRegistry needs;
	needs.loadFromJson(scenario[QStringLiteral("needs")].toArray());
	Economy::EmploymentRuleBook rules;
	rules.loadFromJson(scenario[QStringLiteral("rules")].toArray());
	Economy::BusinessRegistry businesses;
	businesses.loadFromJson(scenario[QStringLiteral("businesses")].toArray());

	Economy::AllocationConfig config;
	const QJsonObject configJson = scenario[QStringLiteral("config")].toObject();
	config.seed = static_cast<quint64>(configJson[QStringLiteral("seed")].toDouble());
	config.maxIterations = configJson[QStringLiteral("maxIterations")].toInt(4);
	config.occupationDependentNeeds =
		configJson[QStringLiteral("occupationDependentNeeds")].toBool(false);

	run.result = Economy::WorkforceAllocator::allocate(pops, businesses.allBusinesses(),
													   rules, needs, config);
	return run;
}

} // namespace

TEST_CASE("The WoD economy scenario matches its golden allocation state",
		  "[economy][golden][economy-golden]")
{
	const WodRun run = runWodScenario();
	const Economy::AllocationResult& result = run.result;
	const QJsonObject actual = result.toJson();

	REQUIRE(result.iterations == 1);
	REQUIRE(result.converged);
	REQUIRE_FALSE(result.needs.isEmpty());
	REQUIRE_FALSE(result.serviceSlots.isEmpty());
	REQUIRE_FALSE(result.assignments.isEmpty());
	REQUIRE_FALSE(result.remainingPool.isEmpty());
	REQUIRE_FALSE(result.unmet.isEmpty());

	// Population conservation over the whole realistic dataset.
	QMap<Economy::PopGroupKey, qint64> finalPool;
	for (const Economy::Assignment& assignment : result.assignments)
		finalPool[assignment.popKey] += assignment.quantity;
	for (const Economy::PopGroup& group : result.remainingPool)
		finalPool[group.key] += group.quantity;
	REQUIRE(run.initialPool == finalPool);

	// Headline outcomes of the scenario.
	REQUIRE(assignedForOccupation(result, 3) > 0);        // farmers
	REQUIRE(assignedForOccupation(result, 6) == 100000);   // mines, fully staffed
	REQUIRE(assignedForOccupation(result, 14) == 1500);    // nobles; area 8 is unmet
	REQUIRE(assignedForOccupation(result, 12) > 0);        // clergy
	REQUIRE(assignedForOccupation(result, 8) > 0);         // servicemen

	// Determinism on the realistic dataset.
	const Economy::AllocationResult second = runWodScenario().result;
	REQUIRE(second.toJson() == actual);

	// Golden fixture lifecycle: generated on first run (or when
	// QD_WRITE_ECONOMY_GOLDEN is set), then compared on every later run.
	// __FILE__ is an absolute source path under this qmake configuration.
	const QString sourceDataDir =
		QFileInfo(QString::fromUtf8(__FILE__)).absolutePath() +
		QStringLiteral("/data");
	const QString expectedPath =
		sourceDataDir + QStringLiteral("/economy_wod_expected.json");
	const QString expectedResource =
		QStringLiteral(":/goldens/economy_wod_expected.json");

	if (qEnvironmentVariableIsSet("QD_WRITE_ECONOMY_GOLDEN") ||
		(!QFile::exists(expectedPath) && !QFile::exists(expectedResource))) {
		QFile file(expectedPath);
		REQUIRE(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
		file.write(QJsonDocument(actual).toJson(QJsonDocument::Compact));
		file.close();
		WARN("Wrote economy golden: " + expectedPath.toStdString());
		return;
	}

	const QJsonObject expected = QFile::exists(expectedResource)
		? loadJsonObject(expectedResource)
		: loadJsonObject(expectedPath);
	REQUIRE(actual == expected);
}

