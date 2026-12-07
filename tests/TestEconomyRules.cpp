#include <catch2/catch_test_macros.hpp>

#include "Economy/EmploymentRule.hpp"
#include "TestEconomyCommon.hpp"

using namespace Economy;

TEST_CASE("EmploymentScope matches and orders by specificity", "[economy][rules]")
{
	auto country = TestWorld::makeCountry(4, QStringLiteral("Etrand"));
	auto region = TestWorld::makeRegion(5, country, QStringLiteral("Northern Mountains"));
	auto area = TestWorld::makeArea(12, region, QStringLiteral("Hro'z"));

	EmploymentScope global;
	REQUIRE(global.matches(*area));
	REQUIRE(global.specificity() == 0);

	EmploymentScope countryScope{ScopeType::Country, 4};
	REQUIRE(countryScope.matches(*area));
	REQUIRE(countryScope.specificity() == 1);
	REQUIRE_FALSE((EmploymentScope{ScopeType::Country, 99}).matches(*area));

	EmploymentScope regionScope{ScopeType::Region, 5};
	REQUIRE(regionScope.matches(*area));
	REQUIRE(regionScope.specificity() == 2);
	REQUIRE_FALSE((EmploymentScope{ScopeType::Region, 6}).matches(*area));

	EmploymentScope areaScope{ScopeType::Area, 12};
	REQUIRE(areaScope.matches(*area));
	REQUIRE(areaScope.specificity() == 3);
	REQUIRE_FALSE((EmploymentScope{ScopeType::Area, 13}).matches(*area));
}

TEST_CASE("Employment constraints filter pop groups", "[economy][rules]")
{
	const PopGroupKey humanMale{12, 6, 3, 2, false};
	const PopGroupKey dwarfMale{12, 11, 13, 2, false};
	const PopGroupKey humanFemale{12, 6, 3, 2, true};

	EmploymentConstraint unrestricted;
	REQUIRE(unrestricted.isUnrestricted());
	REQUIRE(unrestricted.allows(humanMale));
	REQUIRE(unrestricted.allows(dwarfMale));

	EmploymentConstraint byRace = TestWorld::makeConstraint({6});
	REQUIRE(byRace.allows(humanMale));
	REQUIRE_FALSE(byRace.allows(dwarfMale));

	EmploymentConstraint byReligion = TestWorld::makeConstraint({}, {3});
	REQUIRE(byReligion.allows(humanMale));
	REQUIRE_FALSE(byReligion.allows(dwarfMale));

	EmploymentConstraint femaleOnly =
		TestWorld::makeConstraint({}, {}, {}, GenderRule::FemaleOnly);
	REQUIRE_FALSE(femaleOnly.allows(humanMale));
	REQUIRE(femaleOnly.allows(humanFemale));

	EmploymentConstraint maleOnly =
		TestWorld::makeConstraint({}, {}, {}, GenderRule::MaleOnly);
	REQUIRE(maleOnly.allows(humanMale));
	REQUIRE_FALSE(maleOnly.allows(humanFemale));
}

TEST_CASE("Employment bias applies scaled multiplicative factors", "[economy][rules]")
{
	EmploymentBias bias;
	bias.race.insert(11, scaleWeight(3.0)); // Dwarves
	bias.race.insert(1, scaleWeight(0.1));  // Elves

	REQUIRE(bias.factorFor(PopGroupKey{12, 11, 3, 2, false}) == 3000000);
	REQUIRE(bias.factorFor(PopGroupKey{12, 1, 3, 2, false}) == 100000);
	REQUIRE(bias.factorFor(PopGroupKey{12, 6, 3, 2, false}) == kWeightScale);
	REQUIRE_FALSE(bias.isIdentity());

	bias.female = 0;
	REQUIRE(bias.factorFor(PopGroupKey{12, 6, 3, 2, true}) == 0);

	EmploymentBias identity;
	REQUIRE(identity.isIdentity());
	REQUIRE(identity.factorFor(PopGroupKey{12, 6, 3, 2, false}) == kWeightScale);
}

TEST_CASE("Rule book picks the most specific scope (Etrand example)", "[economy][rules]")
{
	auto country = TestWorld::makeCountry(4, QStringLiteral("Etrand"));
	auto northern = TestWorld::makeRegion(5, country, QStringLiteral("Northern Mountains"));
	auto plains = TestWorld::makeRegion(6, country, QStringLiteral("Great Plain"));
	auto northernArea = TestWorld::makeArea(12, northern, QStringLiteral("Northern Hold"));
	auto plainsArea = TestWorld::makeArea(13, plains, QStringLiteral("Plains Town"));

	auto noble = TestWorld::makeOccupation(14, QStringLiteral("Noble"));

	EmploymentBias regionBias;
	regionBias.race.insert(11, scaleWeight(2.0));

	EmploymentRuleBook book;
	book.addRule(QSharedPointer<EmploymentRule>(new EmploymentRule(
		1, EmploymentScope{ScopeType::Country, 4}, noble,
		TestWorld::makeConstraint({6}, {3}), EmploymentBias())));
	book.addRule(QSharedPointer<EmploymentRule>(new EmploymentRule(
		2, EmploymentScope{ScopeType::Region, 5}, noble,
		TestWorld::makeConstraint({11}, {13}), regionBias)));

	auto northernRule = book.effectiveRule(*northernArea, 14);
	REQUIRE(northernRule);
	REQUIRE(northernRule->getRuleId() == 2);
	REQUIRE(northernRule->getHard().allowedRaces.contains(11));
	REQUIRE(northernRule->getHard().allowedReligions.contains(13));

	auto plainsRule = book.effectiveRule(*plainsArea, 14);
	REQUIRE(plainsRule);
	REQUIRE(plainsRule->getRuleId() == 1);
	REQUIRE(plainsRule->getHard().allowedRaces.contains(6));
	REQUIRE(plainsRule->getHard().allowedReligions.contains(3));

	REQUIRE_FALSE(book.effectiveRule(*northernArea, 99));
	REQUIRE(book.effectiveConstraint(*plainsArea, 14).allowedRaces.contains(6));
	REQUIRE(book.effectiveBias(*northernArea, 14)
				.factorFor(PopGroupKey{12, 11, 13, 2, false}) == 2000000);
}

TEST_CASE("Rule book JSON round-trips", "[economy][rules]")
{
	auto country = TestWorld::makeCountry(4);
	auto northern = TestWorld::makeRegion(5, country);
	auto area = TestWorld::makeArea(12, northern);
	auto noble = TestWorld::makeOccupation(14);

	EmploymentBias bias;
	bias.race.insert(11, scaleWeight(2.0));
	bias.religion.insert(13, scaleWeight(1.5));

	EmploymentRuleBook book;
	book.addRule(QSharedPointer<EmploymentRule>(new EmploymentRule(
		2, EmploymentScope{ScopeType::Region, 5}, noble,
		TestWorld::makeConstraint({11}, {13}), bias)));

	const QJsonArray saved = book.saveToJson();
	REQUIRE(saved.size() == 1);

	EmploymentRuleBook restored;
	restored.loadFromJson(saved);
	auto rule = restored.effectiveRule(*area, 14);
	REQUIRE(rule);
	REQUIRE(rule->getRuleId() == 2);
	REQUIRE(rule->getHard().allowedRaces.contains(11));
	REQUIRE(rule->getHard().allowedReligions.contains(13));
	REQUIRE(rule->getSoft().factorFor(PopGroupKey{12, 11, 13, 2, false}) == 3000000);
	REQUIRE(restored.toJson() == book.toJson());
}
