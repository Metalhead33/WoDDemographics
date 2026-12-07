#ifndef ECONOMY_EMPLOYMENTRULE_HPP
#define ECONOMY_EMPLOYMENTRULE_HPP

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QSharedPointer>

#include "EconomyTypes.hpp"

class Area;
class Occupation;

namespace Economy {

class EmploymentRule : public QObject
{
	Q_OBJECT
private:
	int ruleId = 0;
	EmploymentScope scope;
	QSharedPointer<Occupation> occupation;
	EmploymentConstraint hard;
	EmploymentBias soft;

public:
	explicit EmploymentRule(QObject* parent = nullptr);
	EmploymentRule(int id, const EmploymentScope& scope,
				   const QSharedPointer<Occupation>& occupation,
				   const EmploymentConstraint& hard = EmploymentConstraint(),
				   const EmploymentBias& soft = EmploymentBias(),
				   QObject* parent = nullptr);

	int getRuleId() const;
	void setRuleId(int value);

	const EmploymentScope& getScope() const;
	void setScope(const EmploymentScope& value);

	QSharedPointer<Occupation> getOccupation() const;
	void setOccupation(const QSharedPointer<Occupation>& value);

	const EmploymentConstraint& getHard() const;
	void setHard(const EmploymentConstraint& value);

	const EmploymentBias& getSoft() const;
	void setSoft(const EmploymentBias& value);

	bool appliesTo(const Area& area, int occupationId) const;

	QJsonObject toJson() const;
	static QSharedPointer<EmploymentRule> fromJson(const QJsonObject& json,
												   QObject* parent = nullptr);
};

class EmploymentRuleBook : public QObject
{
	Q_OBJECT
private:
	QList<QSharedPointer<EmploymentRule>> rules;

public:
	explicit EmploymentRuleBook(QObject* parent = nullptr);

	void addRule(const QSharedPointer<EmploymentRule>& rule);
	void clear();
	bool isEmpty() const;
	const QList<QSharedPointer<EmploymentRule>>& getRules() const;

	// Most specific matching scope wins; equal specificity is broken by the
	// lowest rule id.
	QSharedPointer<EmploymentRule> effectiveRule(const Area& area, int occupationId) const;
	EmploymentConstraint effectiveConstraint(const Area& area, int occupationId) const;
	EmploymentBias effectiveBias(const Area& area, int occupationId) const;

	QJsonArray saveToJson() const;
	void loadFromJson(const QJsonArray& json);
	QJsonObject toJson() const;
	void fromJson(const QJsonObject& json);
};

} // namespace Economy

#endif // ECONOMY_EMPLOYMENTRULE_HPP
