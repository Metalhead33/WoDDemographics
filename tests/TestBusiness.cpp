#include <catch2/catch_test_macros.hpp>

#include <QJsonArray>
#include <QJsonObject>
#include <QSharedPointer>

#include "Data/AgeGroup.hpp"
#include "Data/Business.hpp"
#include "Data/JobDemand.hpp"
#include "Data/Occupation.hpp"
#include "Data/Pop.hpp"
#include "Data/Race.hpp"
#include "Data/Religion.hpp"
#include "TestHelpers.hpp"

namespace
{

QSharedPointer<Occupation> makeOccupation(int id, const QString& name)
{
	auto pointer = QSharedPointer<Occupation>(new Occupation(id));
	pointer->setOccupationName(name);
	return pointer;
}

QSharedPointer<Race> makeRace(int id, const QString& name)
{
	auto pointer = QSharedPointer<Race>(new Race(id));
	pointer->setRaceName(name);
	return pointer;
}

QSharedPointer<Religion> makeReligion(int id, const QString& name)
{
	auto pointer = QSharedPointer<Religion>(new Religion(id));
	pointer->setReligionName(name);
	return pointer;
}

QSharedPointer<AgeGroup> makeAgeGroup(int id, const QString& name)
{
	auto pointer = QSharedPointer<AgeGroup>(new AgeGroup(id));
	pointer->setAgeGroupName(name);
	return pointer;
}

} // namespace

TEST_CASE("JobDemand filters pop by gender", "[business][jobdemand]")
{
	auto occupation = makeOccupation(1, QStringLiteral("Farmer"));
	auto race = makeRace(1, QStringLiteral("Human"));
	auto religion = makeReligion(1, QStringLiteral("Folk"));
	auto agegroup = makeAgeGroup(1, QStringLiteral("Adult"));

	JobDemand demand;
	demand.setJobOpenings(10);
	demand.setJobOutput(occupation);
	demand.setGendersAllowed(JobDemand::MALE_ONLY);

	Pop male(1, 100, QSharedPointer<Area>(), race, religion, occupation, agegroup, false);
	Pop female(2, 100, QSharedPointer<Area>(), race, religion, occupation, agegroup, true);

	REQUIRE(demand.doesPopMeetRequirements(male));
	REQUIRE_FALSE(demand.doesPopMeetRequirements(female));

	demand.setGendersAllowed(JobDemand::FEMALE_ONLY);
	REQUIRE_FALSE(demand.doesPopMeetRequirements(male));
	REQUIRE(demand.doesPopMeetRequirements(female));

	demand.setGendersAllowed(JobDemand::ALL);
	REQUIRE(demand.doesPopMeetRequirements(male));
	REQUIRE(demand.doesPopMeetRequirements(female));
}

TEST_CASE("JobDemand empty allow-lists mean don't care", "[business][jobdemand]")
{
	auto occupation = makeOccupation(1, QStringLiteral("Farmer"));
	auto race = makeRace(1, QStringLiteral("Human"));
	auto otherRace = makeRace(2, QStringLiteral("Elf"));
	auto religion = makeReligion(1, QStringLiteral("Folk"));
	auto otherReligion = makeReligion(2, QStringLiteral("Raven"));
	auto agegroup = makeAgeGroup(1, QStringLiteral("Adult"));
	auto otherAgegroup = makeAgeGroup(2, QStringLiteral("Child"));

	JobDemand demand;
	demand.setJobOpenings(10);
	demand.setJobOutput(occupation);
	demand.setGendersAllowed(JobDemand::ALL);

	Pop pop(1, 100, QSharedPointer<Area>(), race, religion, occupation, agegroup, false);
	REQUIRE(demand.doesPopMeetRequirements(pop));

	demand.getAllowedRaces().insert(race);
	REQUIRE(demand.doesPopMeetRequirements(pop));
	Pop elven(2, 100, QSharedPointer<Area>(), otherRace, religion, occupation, agegroup, false);
	REQUIRE_FALSE(demand.doesPopMeetRequirements(elven));

	demand.getAllowedReligions().insert(religion);
	Pop heretic(3, 100, QSharedPointer<Area>(), race, otherReligion, occupation, agegroup, false);
	REQUIRE_FALSE(demand.doesPopMeetRequirements(heretic));

	demand.getAllowedAgeGroups().insert(agegroup);
	Pop child(4, 100, QSharedPointer<Area>(), race, religion, occupation, otherAgegroup, false);
	REQUIRE_FALSE(demand.doesPopMeetRequirements(child));
}

TEST_CASE("JobDemand splits a matching pop", "[business][jobdemand]")
{
	auto occupation = makeOccupation(1, QStringLiteral("Farmer"));
	auto race = makeRace(1, QStringLiteral("Human"));
	auto religion = makeReligion(1, QStringLiteral("Folk"));
	auto agegroup = makeAgeGroup(1, QStringLiteral("Adult"));

	JobDemand demand;
	demand.setJobOpenings(10);
	demand.setJobOutput(occupation);
	demand.setGendersAllowed(JobDemand::ALL);

	Pop pop(1, 100, QSharedPointer<Area>(), race, religion, occupation, agegroup, false);

	Pop hired = demand.splitPopIfReqsAreMet(pop, 5);
	REQUIRE(hired.getQuantity() == 5);
	REQUIRE(hired.getOccupation() == occupation);
	REQUIRE(pop.getQuantity() == 95);
	REQUIRE(demand.getJobOpenings() == 5);

	// Once the openings are exhausted nothing more is split off.
	demand.setJobOpenings(0);
	Pop none = demand.splitPopIfReqsAreMet(pop, 5);
	REQUIRE(none.getOccupation().isNull());
	REQUIRE(pop.getQuantity() == 95);
	REQUIRE(demand.getJobOpenings() == 0);
}

TEST_CASE("JobDemand round-trips through JSON", "[business][jobdemand]")
{
	auto occupation = makeOccupation(1, QStringLiteral("Farmer"));
	auto race = makeRace(1, QStringLiteral("Human"));
	auto religion = makeReligion(1, QStringLiteral("Folk"));
	auto agegroup = makeAgeGroup(1, QStringLiteral("Adult"));

	JobDemand demand;
	demand.setJobOpenings(12);
	demand.setJobOutput(occupation);
	demand.setGendersAllowed(JobDemand::MALE_ONLY);
	demand.getAllowedRaces().insert(race);
	demand.getAllowedReligions().insert(religion);
	demand.getAllowedAgeGroups().insert(agegroup);

	QJsonObject json = demand.saveToJson();
	REQUIRE(json[QStringLiteral("jobOpenings")].toInt() == 12);
	REQUIRE(json[QStringLiteral("isMaleAllowed")].toBool());
	REQUIRE_FALSE(json[QStringLiteral("isFemaleAllowed")].toBool());
	REQUIRE(json[QStringLiteral("jobOutput")].toInt() == 1);
	REQUIRE(json[QStringLiteral("allowedRaces")].toArray().size() == 1);
	REQUIRE(json[QStringLiteral("allowedReligions")].toArray().size() == 1);
	REQUIRE(json[QStringLiteral("allowedAgeGroups")].toArray().size() == 1);

	MapResolver<Occupation> occupations;
	occupations.add(1, occupation);
	MapResolver<Race> races;
	races.add(1, race);
	MapResolver<Religion> religions;
	religions.add(1, religion);
	MapResolver<AgeGroup> ageGroups;
	ageGroups.add(1, agegroup);

	JobDemand restored;
	restored.loadFromJson(json, occupations, races, religions, ageGroups);

	REQUIRE(restored.getJobOpenings() == 12);
	REQUIRE(restored.getJobOutput() == occupation);
	REQUIRE(restored.getGendersAllowed().testFlag(JobDemand::MALE_ONLY));
	REQUIRE_FALSE(restored.getGendersAllowed().testFlag(JobDemand::FEMALE_ONLY));
	REQUIRE(restored.getAllowedRaces().contains(race));
	REQUIRE(restored.getAllowedReligions().contains(religion));
	REQUIRE(restored.getAllowedAgeGroups().contains(agegroup));
}

TEST_CASE("Business location flags are exposed", "[business]")
{
	Business business;
	business.setName(QStringLiteral("Farm"));
	business.setSupportValue(42);
	business.setLocation(Business::RURAL_ONLY);

	REQUIRE(business.getName() == QStringLiteral("Farm"));
	REQUIRE(business.getSupportValue() == 42);
	REQUIRE(business.isAllowedInRural());
	REQUIRE_FALSE(business.isAllowedInUrbanl());

	business.setLocation(Business::ANYWHERE);
	REQUIRE(business.isAllowedInRural());
	REQUIRE(business.isAllowedInUrbanl());
}

TEST_CASE("Business scales the demands it offers", "[business]")
{
	auto occupation = makeOccupation(1, QStringLiteral("Farmer"));

	JobDemand demand;
	demand.setJobOpenings(3);
	demand.setJobOutput(occupation);
	demand.setGendersAllowed(JobDemand::ALL);

	Business business;
	business.setName(QStringLiteral("Farm"));
	business.getJobsOffered().insert(QStringLiteral("worker"), demand);

	Business::DemandVector doubled = business.querryDemands(2);
	REQUIRE(doubled.size() == 1);
	REQUIRE(doubled.first().getJobOpenings() == 6);

	Business::DemandVector fractional = business.querryDemands(1.5);
	REQUIRE(fractional.size() == 1);
	REQUIRE(fractional.first().getJobOpenings() == 4);

	Business::DemandVector appended;
	business.querryDemands(appended, 3);
	REQUIRE(appended.size() == 1);
	REQUIRE(appended.first().getJobOpenings() == 9);
}

TEST_CASE("Business round-trips through JSON", "[business]")
{
	auto occupation = makeOccupation(1, QStringLiteral("Farmer"));
	auto race = makeRace(1, QStringLiteral("Human"));
	auto religion = makeReligion(1, QStringLiteral("Folk"));
	auto agegroup = makeAgeGroup(1, QStringLiteral("Adult"));

	JobDemand demand;
	demand.setJobOpenings(3);
	demand.setJobOutput(occupation);
	demand.setGendersAllowed(JobDemand::ALL);

	Business business;
	business.setName(QStringLiteral("Farm"));
	business.setSupportValue(42);
	business.setLocation(Business::RURAL_ONLY);
	business.getJobsOffered().insert(QStringLiteral("worker"), demand);

	QJsonObject json = business.saveToJson();
	REQUIRE(json[QStringLiteral("name")].toString() == QStringLiteral("Farm"));
	REQUIRE(json[QStringLiteral("supportValue")].toInt() == 42);
	REQUIRE(json[QStringLiteral("allowedInRural")].toBool());
	REQUIRE_FALSE(json[QStringLiteral("allowedInUrban")].toBool());
	REQUIRE(json[QStringLiteral("jobsOffered")].toObject().size() == 1);

	MapResolver<Occupation> occupations;
	occupations.add(1, occupation);
	MapResolver<Race> races;
	races.add(1, race);
	MapResolver<Religion> religions;
	religions.add(1, religion);
	MapResolver<AgeGroup> ageGroups;
	ageGroups.add(1, agegroup);

	Business restored;
	restored.loadFromJson(json, occupations, races, religions, ageGroups);

	REQUIRE(restored.getName() == QStringLiteral("Farm"));
	REQUIRE(restored.getSupportValue() == 42);
	REQUIRE(restored.isAllowedInRural());
	REQUIRE_FALSE(restored.isAllowedInUrbanl());
	REQUIRE(restored.getJobsOffered().size() == 1);

	const JobDemand& restoredDemand = restored.getJobsOffered()[QStringLiteral("worker")];
	REQUIRE(restoredDemand.getJobOpenings() == 3);
	REQUIRE(restoredDemand.getJobOutput() == occupation);
}


