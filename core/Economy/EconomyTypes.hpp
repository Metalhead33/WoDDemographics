#ifndef ECONOMY_ECONOMYTYPES_HPP
#define ECONOMY_ECONOMYTYPES_HPP

#include <QJsonArray>
#include <QJsonObject>
#include <QMap>
#include <QSet>
#include <QSharedPointer>
#include <QString>
#include <QtGlobal>
#include <tuple>

class Area;

namespace Economy {

// All soft weights are fixed-point integers: 1000000 == 1.0.
constexpr qint64 kWeightScale = 1000000;

qint64 scaleWeight(double value);
// (a * b) / kWeightScale, for two fixed-point values.
qint64 mulScale(qint64 a, qint64 b);

enum class GenderRule { Both = 0, MaleOnly = 1, FemaleOnly = 2 };
enum class ScopeType { Global = 0, Country = 1, Region = 2, Area = 3 };
enum class PartitionKind {
	None = 0,
	Religion = 1,
	Race = 2,
	AgeGroup = 3,
	Gender = 4,
	Culture = 5 // reserved for a future culture attribute
};
enum class OfferSource { Fixed = 0, NeedDriven = 1 };
enum class BusinessLocation { Nowhere = 0, Rural = 1, Urban = 2, Anywhere = 3 };

QString toString(GenderRule value);
GenderRule genderRuleFromString(const QString& value);
QString toString(ScopeType value);
ScopeType scopeTypeFromString(const QString& value);
QString toString(PartitionKind value);
PartitionKind partitionKindFromString(const QString& value);
QString toString(OfferSource value);
OfferSource offerSourceFromString(const QString& value);
QString toString(BusinessLocation value);
BusinessLocation businessLocationFromString(const QString& value);

// Canonical, deterministically ordered demographic key. Occupation is assigned
// by the allocator and is deliberately not part of this key.
struct PopGroupKey {
	int areaId = 0;
	int raceId = 0;
	int religionId = 0;
	int ageGroupId = 0;
	bool female = false;

	bool operator==(const PopGroupKey& other) const;
	bool operator!=(const PopGroupKey& other) const { return !(*this == other); }
	bool operator<(const PopGroupKey& other) const;

	QJsonObject toJson() const;
	static PopGroupKey fromJson(const QJsonObject& json);
};

struct PopGroup {
	PopGroupKey key;
	qint64 quantity = 0;
};

// The demographic shape of a service provider. 0/Both means "any".
struct ProviderProfile {
	int raceId = 0;
	int religionId = 0;
	int ageGroupId = 0;
	GenderRule gender = GenderRule::Both;
	int cultureId = 0;

	bool matches(const PopGroupKey& key) const;
	bool operator==(const ProviderProfile& other) const;
	bool operator<(const ProviderProfile& other) const;

	QJsonObject toJson() const;
	static ProviderProfile fromJson(const QJsonObject& json);
};

// A hard boundary rule applies to a scope and becomes more specific as the
// scope narrows: Global < Country < Region < Area.
struct EmploymentScope {
	ScopeType type = ScopeType::Global;
	int scopeId = 0;

	int specificity() const;
	bool matches(const Area& area) const;

	QJsonObject toJson() const;
	static EmploymentScope fromJson(const QJsonObject& json);
};

struct EmploymentConstraint {
	QSet<int> allowedRaces;      // empty = don't care
	QSet<int> allowedReligions;  // empty = don't care
	QSet<int> allowedAgeGroups;  // empty = don't care
	GenderRule gender = GenderRule::Both;

	bool allows(const PopGroupKey& key) const;
	bool isUnrestricted() const;

	QJsonObject toJson() const;
	static EmploymentConstraint fromJson(const QJsonObject& json);
};

// Soft supply-side preferences. A missing map entry means 1.0.
struct EmploymentBias {
	QMap<int, qint64> race;
	QMap<int, qint64> religion;
	QMap<int, qint64> ageGroup;
	qint64 male = kWeightScale;
	qint64 female = kWeightScale;

	qint64 factorFor(const PopGroupKey& key) const;
	bool isIdentity() const;

	QJsonObject toJson() const;
	static EmploymentBias fromJson(const QJsonObject& json);
};

QJsonArray sortedIntArray(const QSet<int>& values);
QSet<int> intSetFromJson(const QJsonArray& values);
QJsonObject scaledMapToJson(const QMap<int, qint64>& values);
QMap<int, qint64> scaledMapFromJson(const QJsonObject& json);

} // namespace Economy

#endif // ECONOMY_ECONOMYTYPES_HPP
