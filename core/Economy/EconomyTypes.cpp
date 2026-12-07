#include "EconomyTypes.hpp"

#include <algorithm>
#include <cmath>

#include "Data/Area.hpp"

namespace Economy {

qint64 scaleWeight(double value)
{
	return static_cast<qint64>(std::llround(value * static_cast<double>(kWeightScale)));
}

qint64 mulScale(qint64 a, qint64 b)
{
	return (a * b) / kWeightScale;
}

QString toString(GenderRule value)
{
	switch (value) {
	case GenderRule::MaleOnly:
		return QStringLiteral("male");
	case GenderRule::FemaleOnly:
		return QStringLiteral("female");
	case GenderRule::Both:
	default:
		return QStringLiteral("both");
	}
}

GenderRule genderRuleFromString(const QString& value)
{
	if (value == QStringLiteral("male")) return GenderRule::MaleOnly;
	if (value == QStringLiteral("female")) return GenderRule::FemaleOnly;
	return GenderRule::Both;
}

QString toString(ScopeType value)
{
	switch (value) {
	case ScopeType::Country:
		return QStringLiteral("country");
	case ScopeType::Region:
		return QStringLiteral("region");
	case ScopeType::Area:
		return QStringLiteral("area");
	case ScopeType::Global:
	default:
		return QStringLiteral("global");
	}
}

ScopeType scopeTypeFromString(const QString& value)
{
	if (value == QStringLiteral("country")) return ScopeType::Country;
	if (value == QStringLiteral("region")) return ScopeType::Region;
	if (value == QStringLiteral("area")) return ScopeType::Area;
	return ScopeType::Global;
}

QString toString(PartitionKind value)
{
	switch (value) {
	case PartitionKind::Religion:
		return QStringLiteral("religion");
	case PartitionKind::Race:
		return QStringLiteral("race");
	case PartitionKind::AgeGroup:
		return QStringLiteral("ageGroup");
	case PartitionKind::Gender:
		return QStringLiteral("gender");
	case PartitionKind::Culture:
		return QStringLiteral("culture");
	case PartitionKind::None:
	default:
		return QStringLiteral("none");
	}
}

PartitionKind partitionKindFromString(const QString& value)
{
	if (value == QStringLiteral("religion")) return PartitionKind::Religion;
	if (value == QStringLiteral("race")) return PartitionKind::Race;
	if (value == QStringLiteral("ageGroup")) return PartitionKind::AgeGroup;
	if (value == QStringLiteral("gender")) return PartitionKind::Gender;
	if (value == QStringLiteral("culture")) return PartitionKind::Culture;
	return PartitionKind::None;
}

QString toString(OfferSource value)
{
	return value == OfferSource::NeedDriven ? QStringLiteral("needDriven")
											: QStringLiteral("fixed");
}

OfferSource offerSourceFromString(const QString& value)
{
	return value == QStringLiteral("needDriven") ? OfferSource::NeedDriven
												 : OfferSource::Fixed;
}

QString toString(BusinessLocation value)
{
	switch (value) {
	case BusinessLocation::Rural:
		return QStringLiteral("rural");
	case BusinessLocation::Urban:
		return QStringLiteral("urban");
	case BusinessLocation::Anywhere:
		return QStringLiteral("anywhere");
	case BusinessLocation::Nowhere:
	default:
		return QStringLiteral("nowhere");
	}
}

BusinessLocation businessLocationFromString(const QString& value)
{
	if (value == QStringLiteral("rural")) return BusinessLocation::Rural;
	if (value == QStringLiteral("urban")) return BusinessLocation::Urban;
	if (value == QStringLiteral("anywhere")) return BusinessLocation::Anywhere;
	return BusinessLocation::Nowhere;
}

bool PopGroupKey::operator==(const PopGroupKey& other) const
{
	return std::tie(areaId, raceId, religionId, ageGroupId, female) ==
		   std::tie(other.areaId, other.raceId, other.religionId,
					other.ageGroupId, other.female);
}

bool PopGroupKey::operator<(const PopGroupKey& other) const
{
	return std::tie(areaId, raceId, religionId, ageGroupId, female) <
		   std::tie(other.areaId, other.raceId, other.religionId,
					other.ageGroupId, other.female);
}

QJsonObject PopGroupKey::toJson() const
{
	QJsonObject json;
	json[QStringLiteral("areaId")] = areaId;
	json[QStringLiteral("raceId")] = raceId;
	json[QStringLiteral("religionId")] = religionId;
	json[QStringLiteral("ageGroupId")] = ageGroupId;
	json[QStringLiteral("female")] = female;
	return json;
}

PopGroupKey PopGroupKey::fromJson(const QJsonObject& json)
{
	PopGroupKey key;
	key.areaId = json[QStringLiteral("areaId")].toInt();
	key.raceId = json[QStringLiteral("raceId")].toInt();
	key.religionId = json[QStringLiteral("religionId")].toInt();
	key.ageGroupId = json[QStringLiteral("ageGroupId")].toInt();
	key.female = json[QStringLiteral("female")].toBool();
	return key;
}

bool ProviderProfile::matches(const PopGroupKey& key) const
{
	if (raceId && raceId != key.raceId) return false;
	if (religionId && religionId != key.religionId) return false;
	if (ageGroupId && ageGroupId != key.ageGroupId) return false;
	if (gender == GenderRule::MaleOnly && key.female) return false;
	if (gender == GenderRule::FemaleOnly && !key.female) return false;
	return true;
}

bool ProviderProfile::operator==(const ProviderProfile& other) const
{
	return std::tie(raceId, religionId, ageGroupId, gender, cultureId) ==
		   std::tie(other.raceId, other.religionId, other.ageGroupId,
					other.gender, other.cultureId);
}

bool ProviderProfile::operator<(const ProviderProfile& other) const
{
	return std::tie(raceId, religionId, ageGroupId, gender, cultureId) <
		   std::tie(other.raceId, other.religionId, other.ageGroupId,
					other.gender, other.cultureId);
}

QJsonObject ProviderProfile::toJson() const
{
	QJsonObject json;
	json[QStringLiteral("raceId")] = raceId;
	json[QStringLiteral("religionId")] = religionId;
	json[QStringLiteral("ageGroupId")] = ageGroupId;
	json[QStringLiteral("gender")] = toString(gender);
	json[QStringLiteral("cultureId")] = cultureId;
	return json;
}

ProviderProfile ProviderProfile::fromJson(const QJsonObject& json)
{
	ProviderProfile profile;
	profile.raceId = json[QStringLiteral("raceId")].toInt();
	profile.religionId = json[QStringLiteral("religionId")].toInt();
	profile.ageGroupId = json[QStringLiteral("ageGroupId")].toInt();
	profile.gender = genderRuleFromString(json[QStringLiteral("gender")].toString());
	profile.cultureId = json[QStringLiteral("cultureId")].toInt();
	return profile;
}

int EmploymentScope::specificity() const
{
	return static_cast<int>(type);
}

bool EmploymentScope::matches(const Area& area) const
{
	switch (type) {
	case ScopeType::Global:
		return true;
	case ScopeType::Country:
		return area.getRegion() && area.getRegion()->getCountry() &&
			   area.getRegion()->getCountry()->getCountryID() == scopeId;
	case ScopeType::Region:
		return area.getRegion() && area.getRegion()->getRegionID() == scopeId;
	case ScopeType::Area:
		return area.getAreaID() == scopeId;
	}
	return false;
}

QJsonObject EmploymentScope::toJson() const
{
	QJsonObject json;
	json[QStringLiteral("type")] = toString(type);
	json[QStringLiteral("id")] = scopeId;
	return json;
}

EmploymentScope EmploymentScope::fromJson(const QJsonObject& json)
{
	EmploymentScope scope;
	scope.type = scopeTypeFromString(json[QStringLiteral("type")].toString());
	scope.scopeId = json[QStringLiteral("id")].toInt();
	return scope;
}

bool EmploymentConstraint::allows(const PopGroupKey& key) const
{
	if (!allowedRaces.isEmpty() && !allowedRaces.contains(key.raceId)) return false;
	if (!allowedReligions.isEmpty() && !allowedReligions.contains(key.religionId)) return false;
	if (!allowedAgeGroups.isEmpty() && !allowedAgeGroups.contains(key.ageGroupId)) return false;
	if (gender == GenderRule::MaleOnly && key.female) return false;
	if (gender == GenderRule::FemaleOnly && !key.female) return false;
	return true;
}

bool EmploymentConstraint::isUnrestricted() const
{
	return allowedRaces.isEmpty() && allowedReligions.isEmpty() &&
		   allowedAgeGroups.isEmpty() && gender == GenderRule::Both;
}

QJsonObject EmploymentConstraint::toJson() const
{
	QJsonObject json;
	json[QStringLiteral("races")] = sortedIntArray(allowedRaces);
	json[QStringLiteral("religions")] = sortedIntArray(allowedReligions);
	json[QStringLiteral("ageGroups")] = sortedIntArray(allowedAgeGroups);
	json[QStringLiteral("gender")] = toString(gender);
	return json;
}

EmploymentConstraint EmploymentConstraint::fromJson(const QJsonObject& json)
{
	EmploymentConstraint constraint;
	constraint.allowedRaces = intSetFromJson(json[QStringLiteral("races")].toArray());
	constraint.allowedReligions = intSetFromJson(json[QStringLiteral("religions")].toArray());
	constraint.allowedAgeGroups = intSetFromJson(json[QStringLiteral("ageGroups")].toArray());
	constraint.gender = genderRuleFromString(json[QStringLiteral("gender")].toString());
	return constraint;
}

qint64 EmploymentBias::factorFor(const PopGroupKey& key) const
{
	qint64 factor = key.female ? female : male;
	if (race.contains(key.raceId)) factor = mulScale(factor, race.value(key.raceId));
	if (religion.contains(key.religionId)) factor = mulScale(factor, religion.value(key.religionId));
	if (ageGroup.contains(key.ageGroupId)) factor = mulScale(factor, ageGroup.value(key.ageGroupId));
	return factor;
}

bool EmploymentBias::isIdentity() const
{
	return race.isEmpty() && religion.isEmpty() && ageGroup.isEmpty() &&
		   male == kWeightScale && female == kWeightScale;
}

QJsonObject EmploymentBias::toJson() const
{
	QJsonObject json;
	json[QStringLiteral("race")] = scaledMapToJson(race);
	json[QStringLiteral("religion")] = scaledMapToJson(religion);
	json[QStringLiteral("ageGroup")] = scaledMapToJson(ageGroup);
	json[QStringLiteral("male")] = static_cast<double>(male);
	json[QStringLiteral("female")] = static_cast<double>(female);
	return json;
}

EmploymentBias EmploymentBias::fromJson(const QJsonObject& json)
{
	EmploymentBias bias;
	bias.race = scaledMapFromJson(json[QStringLiteral("race")].toObject());
	bias.religion = scaledMapFromJson(json[QStringLiteral("religion")].toObject());
	bias.ageGroup = scaledMapFromJson(json[QStringLiteral("ageGroup")].toObject());
	if (json.contains(QStringLiteral("male")))
		bias.male = static_cast<qint64>(json[QStringLiteral("male")].toDouble());
	else
		bias.male = kWeightScale;
	if (json.contains(QStringLiteral("female")))
		bias.female = static_cast<qint64>(json[QStringLiteral("female")].toDouble());
	else
		bias.female = kWeightScale;
	return bias;
}

QJsonArray sortedIntArray(const QSet<int>& values)
{
	QList<int> sorted = values.values();
	std::sort(sorted.begin(), sorted.end());
	QJsonArray array;
	for (int value : sorted) array.append(value);
	return array;
}

QSet<int> intSetFromJson(const QJsonArray& values)
{
	QSet<int> result;
	for (const QJsonValue& value : values) result.insert(value.toInt());
	return result;
}

QJsonObject scaledMapToJson(const QMap<int, qint64>& values)
{
	QJsonObject json;
	for (auto it = values.constBegin(); it != values.constEnd(); ++it) {
		json[QString::number(it.key())] = static_cast<double>(it.value());
	}
	return json;
}

QMap<int, qint64> scaledMapFromJson(const QJsonObject& json)
{
	QMap<int, qint64> result;
	for (auto it = json.constBegin(); it != json.constEnd(); ++it) {
		result.insert(it.key().toInt(), static_cast<qint64>(it.value().toDouble()));
	}
	return result;
}

} // namespace Economy


