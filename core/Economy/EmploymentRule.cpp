#include "EmploymentRule.hpp"

#include "Data/Area.hpp"
#include "Data/Occupation.hpp"

namespace Economy {

EmploymentRule::EmploymentRule(QObject* parent) : QObject(parent)
{
}

EmploymentRule::EmploymentRule(int id, const EmploymentScope& scope,
							   const QSharedPointer<Occupation>& occupation,
							   const EmploymentConstraint& hard,
							   const EmploymentBias& soft,
							   QObject* parent)
	: QObject(parent), ruleId(id), scope(scope), occupation(occupation),
	  hard(hard), soft(soft)
{
}

int EmploymentRule::getRuleId() const { return ruleId; }
void EmploymentRule::setRuleId(int value) { ruleId = value; }

const EmploymentScope& EmploymentRule::getScope() const { return scope; }
void EmploymentRule::setScope(const EmploymentScope& value) { scope = value; }

QSharedPointer<Occupation> EmploymentRule::getOccupation() const { return occupation; }
void EmploymentRule::setOccupation(const QSharedPointer<Occupation>& value) { occupation = value; }

const EmploymentConstraint& EmploymentRule::getHard() const { return hard; }
void EmploymentRule::setHard(const EmploymentConstraint& value) { hard = value; }

const EmploymentBias& EmploymentRule::getSoft() const { return soft; }
void EmploymentRule::setSoft(const EmploymentBias& value) { soft = value; }

bool EmploymentRule::appliesTo(const Area& area, int occupationId) const
{
	return occupation && occupation->getOccupationID() == occupationId &&
		   scope.matches(area);
}

QJsonObject EmploymentRule::toJson() const
{
	QJsonObject json;
	json[QStringLiteral("ruleId")] = ruleId;
	json[QStringLiteral("scope")] = scope.toJson();
	json[QStringLiteral("occupationID")] = occupation ? occupation->getOccupationID() : 0;
	json[QStringLiteral("hard")] = hard.toJson();
	json[QStringLiteral("soft")] = soft.toJson();
	return json;
}

QSharedPointer<EmploymentRule> EmploymentRule::fromJson(const QJsonObject& json,
														QObject* parent)
{
	auto rule = QSharedPointer<EmploymentRule>(new EmploymentRule(parent));
	rule->setRuleId(json[QStringLiteral("ruleId")].toInt());
	rule->setScope(EmploymentScope::fromJson(json[QStringLiteral("scope")].toObject()));
	const int occupationId = json[QStringLiteral("occupationID")].toInt();
	if (occupationId)
		rule->setOccupation(QSharedPointer<Occupation>(new Occupation(occupationId)));
	rule->setHard(EmploymentConstraint::fromJson(json[QStringLiteral("hard")].toObject()));
	rule->setSoft(EmploymentBias::fromJson(json[QStringLiteral("soft")].toObject()));
	return rule;
}

EmploymentRuleBook::EmploymentRuleBook(QObject* parent) : QObject(parent)
{
}

void EmploymentRuleBook::addRule(const QSharedPointer<EmploymentRule>& rule)
{
	if (rule) rules.push_back(rule);
}

void EmploymentRuleBook::clear() { rules.clear(); }
bool EmploymentRuleBook::isEmpty() const { return rules.isEmpty(); }
const QList<QSharedPointer<EmploymentRule>>& EmploymentRuleBook::getRules() const { return rules; }

QSharedPointer<EmploymentRule> EmploymentRuleBook::effectiveRule(const Area& area,
																int occupationId) const
{
	QSharedPointer<EmploymentRule> best;
	for (const auto& rule : rules) {
		if (!rule || !rule->appliesTo(area, occupationId)) continue;
		if (!best) {
			best = rule;
			continue;
		}
		const int specificity = rule->getScope().specificity();
		const int bestSpecificity = best->getScope().specificity();
		if (specificity > bestSpecificity ||
			(specificity == bestSpecificity && rule->getRuleId() < best->getRuleId())) {
			best = rule;
		}
	}
	return best;
}

EmploymentConstraint EmploymentRuleBook::effectiveConstraint(const Area& area,
															 int occupationId) const
{
	auto rule = effectiveRule(area, occupationId);
	return rule ? rule->getHard() : EmploymentConstraint();
}

EmploymentBias EmploymentRuleBook::effectiveBias(const Area& area, int occupationId) const
{
	auto rule = effectiveRule(area, occupationId);
	return rule ? rule->getSoft() : EmploymentBias();
}

QJsonArray EmploymentRuleBook::saveToJson() const
{
	QJsonArray array;
	for (const auto& rule : rules) {
		if (rule) array.append(rule->toJson());
	}
	return array;
}

void EmploymentRuleBook::loadFromJson(const QJsonArray& json)
{
	clear();
	for (const QJsonValue& value : json) {
		// The rule book owns the rule through the shared pointer; no QObject
		// parent, otherwise the object would be deleted twice.
		addRule(EmploymentRule::fromJson(value.toObject()));
	}
}

QJsonObject EmploymentRuleBook::toJson() const
{
	QJsonObject json;
	json[QStringLiteral("rules")] = saveToJson();
	return json;
}

void EmploymentRuleBook::fromJson(const QJsonObject& json)
{
	loadFromJson(json[QStringLiteral("rules")].toArray());
}

} // namespace Economy
