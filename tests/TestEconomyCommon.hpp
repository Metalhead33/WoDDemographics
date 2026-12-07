#ifndef TESTECONOMYCOMMON_HPP
#define TESTECONOMYCOMMON_HPP

#include <QSharedPointer>
#include <QString>
#include <initializer_list>

#include "Data/AgeGroup.hpp"
#include "Data/Area.hpp"
#include "Data/Country.hpp"
#include "Data/Occupation.hpp"
#include "Data/Race.hpp"
#include "Data/Region.hpp"
#include "Data/Religion.hpp"
#include "Economy/EconomyTypes.hpp"

namespace TestWorld {

inline QSharedPointer<Country> makeCountry(int id, const QString& name = QString())
{
	auto pointer = QSharedPointer<Country>(new Country(id));
	pointer->setCountryName(name);
	return pointer;
}

inline QSharedPointer<Region> makeRegion(int id, const QSharedPointer<Country>& country,
										 const QString& name = QString())
{
	auto pointer = QSharedPointer<Region>(new Region(id));
	pointer->setRegionName(name);
	pointer->setCountry(country);
	return pointer;
}

inline QSharedPointer<Area> makeArea(int id, const QSharedPointer<Region>& region,
									 const QString& name = QString(), bool rural = false)
{
	auto pointer = QSharedPointer<Area>(new Area(id));
	pointer->setAreaName(name);
	pointer->setRegion(region);
	pointer->setRural(rural);
	return pointer;
}

inline QSharedPointer<Race> makeRace(int id, const QString& name = QString())
{
	auto pointer = QSharedPointer<Race>(new Race(id));
	pointer->setRaceName(name);
	return pointer;
}

inline QSharedPointer<Religion> makeReligion(int id, const QString& name = QString())
{
	auto pointer = QSharedPointer<Religion>(new Religion(id));
	pointer->setReligionName(name);
	return pointer;
}

inline QSharedPointer<Occupation> makeOccupation(int id, const QString& name = QString())
{
	auto pointer = QSharedPointer<Occupation>(new Occupation(id));
	pointer->setOccupationName(name);
	return pointer;
}

inline QSharedPointer<AgeGroup> makeAgeGroup(int id, const QString& name = QString())
{
	auto pointer = QSharedPointer<AgeGroup>(new AgeGroup(id));
	pointer->setAgeGroupName(name);
	return pointer;
}

inline Economy::PopGroup makePopGroup(int areaId, int raceId, int religionId,
									  int ageGroupId, bool female, qint64 quantity)
{
	Economy::PopGroup group;
	group.key = Economy::PopGroupKey{areaId, raceId, religionId, ageGroupId, female};
	group.quantity = quantity;
	return group;
}

inline Economy::EmploymentConstraint makeConstraint(
	std::initializer_list<int> races = {},
	std::initializer_list<int> religions = {},
	std::initializer_list<int> ageGroups = {},
	Economy::GenderRule gender = Economy::GenderRule::Both)
{
	Economy::EmploymentConstraint constraint;
	for (int id : races) constraint.allowedRaces.insert(id);
	for (int id : religions) constraint.allowedReligions.insert(id);
	for (int id : ageGroups) constraint.allowedAgeGroups.insert(id);
	constraint.gender = gender;
	return constraint;
}

inline Economy::ProviderProfile makeProfile(int raceId = 0, int religionId = 0,
											int ageGroupId = 0,
											Economy::GenderRule gender = Economy::GenderRule::Both)
{
	Economy::ProviderProfile profile;
	profile.raceId = raceId;
	profile.religionId = religionId;
	profile.ageGroupId = ageGroupId;
	profile.gender = gender;
	return profile;
}

} // namespace TestWorld

#endif // TESTECONOMYCOMMON_HPP
