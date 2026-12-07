# Economy & Workforce Redesign

Status: implemented (phases 1-4, v1)  
Affected code: `core/Data/JobDemand.*`, `core/Data/Business.*`, new `core/Economy/` module

## 1. Problem statement

The current `JobDemand` is a single slot group: `jobOpenings`, a gender flag, and
three "allow-lists" (races, religions, age groups). `Business` owns a
`QMap<QString, JobDemand>` and scales it with a multiplier. That model cannot
express:

1. **Intentional bias** (stereotypes): Dwarves overrepresented in mining/banking,
   Elves underrepresented in mining, Elves popular in services.
2. **Flexible hard boundaries**: Nobles in Etrand are Human + Titanist globally,
   but Dwarf + Dwarven Religion in the Northern Mountains.
3. **Hard partitionality**: food can be produced by anyone; religion can only be
   served by clergy of the client's religion.
4. **Soft partitionality**: clients prefer providers of their own race, with
   exceptions (Elves popular across races).
5. **Circularity**: pops generate needs, needs generate jobs, jobs are filled by
   the same pops.
6. **Determinism and a serializable intermediate state.**

## 2. Design principles

1. **One population; roles are assignments.** The total population and its
   demographic composition are fixed inputs. Jobs are roles assigned *within*
   that population. Needs are computed per capita from the whole population, so
   assigning a person a job does not change the demand they generate.
2. **One mechanism for hard and soft partitionality.** A single integer
   compatibility matrix `w(client, provider) >= 0` per need type. Hard rules are
   zeros; soft rules are weighted preferences; "don't care" is a constant matrix.
3. **Hard boundaries are scoped rules.** `EmploymentRule` objects carry a scope
   (global/country/region/area) and the most specific matching rule wins. Bias
   lives in the same object.
4. **Determinism is a first-class invariant.** Decisions use integer arithmetic,
   stable ordering by IDs, and an optional counter-based RNG whose state is
   serialized. No iteration over `QHash`, no pointer-address tie-breaks.
5. **Everything derivable is serializable.** Needs, slots, assignments, unmet
   demand, iteration count and RNG counter are part of the JSON state.

## 3. Concepts and data model

### 3.1 PopGroup

An aggregated demographic group; the atom of the allocator.

```cpp
struct PopGroupKey {
    int areaId;
    int raceId;
    int religionId;
    int ageGroupId;
    bool female;
    // occupation is assigned by the allocator; initially Unemployed
};

struct PopGroup {
    PopGroupKey key;
    qint64 quantity;
};
```

Keys sort lexicographically; this is the canonical deterministic order.

### 3.2 ProviderProfile

The demographic shape of a service provider. Used for both soft
partitionality (who clients want) and hard matching (who may serve).

```cpp
struct ProviderProfile {
    int raceId = 0;       // 0 = any
    int religionId = 0;   // 0 = any
    int ageGroupId = 0;   // 0 = any
    GenderRule gender = GenderRule::Both;
    int cultureId = 0;    // future extension
};
```

`ProviderProfile::matches(PopGroupKey)` treats `0`/`Both` as wildcards.

### 3.3 NeedType

Describes a category of demand and how it is served.

```cpp
enum class PartitionKind { None, Religion, Race, AgeGroup, Gender, Culture };

class NeedType : public QObject {
    int id;
    QString name;
    PartitionKind partitionBy;
    QSharedPointer<Occupation> serviceOccupation;
    double capacityPerWorker;   // units of demand one worker serves per tick
    double perCapitaDemand;     // units per person per tick
    QList<ProviderProfile> providerProfiles; // allowed provider shapes
    bool softPartitioned;       // if true, matrix weights apply
};
```

Examples:

- **Food**: `partitionBy=None`, `serviceOccupation=Farmers`,
  `providerProfiles=[any]`, `softPartitioned=false`.
- **Religion**: `partitionBy=Religion`, `serviceOccupation=Clergymen`,
  `providerProfiles=[{religion=R} for each R]`, `softPartitioned=false`
  (hard identity matrix).
- **Services**: `partitionBy=None`, `serviceOccupation=Servicemen`,
  `providerProfiles=[{gender=Female, race=R} for each R]`,
  `softPartitioned=true` (client race preference matrix).

### 3.4 ServiceMatrix

The single mechanism covering hard and soft partitionality.

```
                 provider profile 1   provider profile 2   ...
client bucket 1        w11                  w12
client bucket 2        w21                  w22
```

- Rows are *client buckets*: the partition value (e.g., religion R) or, for
  soft services, the client's demographic key.
- Columns are `ProviderProfile`s.
- `w == 0` is a **hard** prohibition (hard partitionality).
- `w > 0` is a **soft** preference (soft partitionality).
- A constant matrix (all ones) is "no partitionality".

Weights are authored as doubles and immediately quantized to `qint64`
(`lround(w * 1e6)`) so allocation never depends on floating point.

### 3.5 EmploymentRule and EmploymentRuleBook

```cpp
enum class ScopeType { Global = 0, Country = 1, Region = 2, Area = 3 };

struct EmploymentScope {
    ScopeType type = ScopeType::Global;
    int scopeId = 0;            // 0 for Global
    int specificity() const;    // Global=0, Country=1, Region=2, Area=3
};

struct EmploymentConstraint {   // hard boundaries
    QSet<int> allowedRaces;      // empty = don't care
    QSet<int> allowedReligions;  // empty = don't care
    QSet<int> allowedAgeGroups;  // empty = don't care
    GenderRule gender = GenderRule::Both;
    bool allows(const PopGroupKey&) const;
};

struct EmploymentBias {         // soft supply-side preferences
    QMap<int, qint64> race;      // scaled multipliers, 1e6 == 1.0
    QMap<int, qint64> religion;
    QMap<int, qint64> ageGroup;
    qint64 male = 1000000;
    qint64 female = 1000000;
    qint64 factorFor(const PopGroupKey&) const;
};

class EmploymentRule : public QObject {
    int id;
    EmploymentScope scope;
    QSharedPointer<Occupation> occupation;
    EmploymentConstraint hard;
    EmploymentBias soft;
};
```

`EmploymentRuleBook` resolves the effective rule for `(area, occupation)`:

1. Collect every rule whose scope matches the area:
   - Global always matches.
   - Country matches if `area.region.country.id == scopeId`.
   - Region matches if `area.region.id == scopeId`.
   - Area matches if `area.id == scopeId`.
2. Keep the rules for the requested occupation.
3. Pick the **most specific** scope; tie-break by `rule.id`.
4. The winner's `hard` and `soft` are the effective ones.

This exactly encodes the Etrand example:

```
rule A: scope=Country(Etrand), occupation=Noble, hard={Human, Titanist}
rule B: scope=Region(Northern Mountains), occupation=Noble, hard={Dwarf, Dwarven}
```

Everywhere in Etrand rule A applies; in the Northern Mountains rule B is more
specific and wins. Adding an area-level rule later needs no code change.

Bias uses the same scope resolution, so Dwarves can be preferred in mining
globally, more strongly in the Northern Mountains, and Elves can be penalized
in mining without any hard exclusion.

### 3.6 JobOffer (replaces the old JobDemand) and Business

```cpp
enum class OfferSource { Fixed, NeedDriven };

class JobOffer : public QObject {
    int id;
    QSharedPointer<Area> area;
    QSharedPointer<Occupation> occupation;
    OfferSource source = OfferSource::Fixed;
    qint64 fixedCount = 0;          // used when source == Fixed
    int needTypeId = 0;             // used when source == NeedDriven
    int partitionValue = 0;         // religion/race/culture bucket, 0 = none
    ProviderProfile providerProfile;      // optional extra narrowing
    EmploymentConstraint hardOverride;    // optional; empty = use rule book
    EmploymentBias softOverride;          // optional; identity = use rule book
};

class Business : public QObject {
    int id;
    QString name;
    QSharedPointer<Area> area;
    Locations location;             // rural/urban
    int supportValue;
    QList<QSharedPointer<JobOffer>> offers;
};
```

- **Fixed** offers model institutions: noble seats, bureaucratic posts,
  garrison slots. Their count is authored.
- **NeedDriven** offers model services: temples, farms, inns. Their count is
  derived from the need registry and the business capacity.
- A business can mix both.
- `BusinessLocation` filters offers by the area's rural/urban flag.
  `supportValue` is carried through serialization and reserved for future
  business weighting.
- The old `JobDemand` `jobOpenings`/allow-list model is replaced; migration can
  map each old `JobDemand` to a `Fixed` offer with the same allow-lists and a
  multiplier applied to `fixedCount`.

## 4. Deterministic allocation algorithm

Inputs (all sorted by their integer keys before use):

- `QList<PopGroup> pool` — the whole population, occupation = Unemployed.
- `QList<Business> businesses`.
- `EmploymentRuleBook rules`.
- `QMap<int, NeedType> needs`.
- `ServiceMatrixRegistry matrices`.
- `Config { quint64 seed; int maxIterations; TradeScope defaultTradeScope; }`.

```
1.  pool = aggregate(PopTable)                      // sorted by PopGroupKey
2.  repeat up to maxIterations:
3.      needs = computeNeeds(pool, needTypes)       // per area + partition bucket
4.      slots = buildSlots(businesses, needs, matrices)
5.      slots.sort(areaId, occupationId, partitionValue, profileKey, slotId)
6.      assignment.clear(); unmet.clear(); working = pool
7.      for each slot in slots:
8.          candidates = working groups where:
9.              slot.providerProfile.matches(group.key)
10.             effectiveRule(group.area, slot.occupation).hard.allows(group.key)
11.             working[group].quantity > 0
12.         score(group) = effectiveBias(group) * matrixWeight(group, slot.profile)
13.         allocate slot.count workers across candidates using the
14.             capped largest-remainder method (integer arithmetic)
15.         for each selected (group, qty):
16.             assignment.push({group, slot, qty})
17.             working[group].quantity -= qty
18.         unmet.push({slot, slot.count - allocated})
19.     if needs do not depend on occupation:
20.         break
21.     if assignment distribution == previous distribution:
22.         break
23. return {assignment, unmet, needs, slots, iterations, rngState}
```

**Capped largest-remainder allocation** (integer only):

```
totalScore = sum(score_i)
if totalScore == 0: allocate nothing
share_i = floor(count * score_i / totalScore)
remainder_i = (count * score_i) mod totalScore
give each i min(share_i, available_i)
left = count - sum(given)
while left > 0:
    pick i with the largest remainder_i and available_i > given_i
    (tie-break: PopGroupKey ascending)
    given_i += 1; left -= 1
    pop the remainder from a deterministic max-heap
```

If the candidate pool is exhausted, the rest of the slot becomes unmet demand.

**Why this is deterministic:** all quantities are integers; every sort has a
total order (IDs); the remainder tie-break is by key, not by pointer or hash.
v1 uses key-order tie-breaking, so the result is reproducible regardless of the
seed. The seed and RNG counter are carried in the serialized state, and the
`useSeededTieBreak` flag is reserved for future seeded tie-breaking.

## 5. Circularity

The circularity is broken by separating **demand** from **roles**:

- Needs are per-capita over the **entire population**, before any job is
  assigned. A person who becomes a farmer still eats the same amount, so the
  food demand computed before assignment is correct.
- Filling a slot uses `Pop::splitOff` on the same pool: the worker is moved
  from "unemployed" to the job's occupation, but the total population and its
  race/religion/age/gender distribution are unchanged. No new people are
  invented and nobody is double-counted.
- Therefore one pass is sufficient whenever need coefficients depend only on
  demographic attributes.

If a need coefficient depends on occupation (e.g., nobles consume more), use the
bounded fixed-point loop above:

1. Start with every pop unemployed.
2. Compute needs.
3. Assign roles.
4. Recompute needs with the new occupation distribution.
5. Repeat until the assignment vector is unchanged or `maxIterations` is hit.

Each iteration is deterministic; the final `iteration` and `converged` flag are
serialized. A non-converged result is not an error: it is a reportable state.

## 6. Immigration and migration (optional stage)

Two independent, opt-in mechanisms:

- **Relocation of existing pops**: after allocation, unfilled slots create a
  pull. Unemployed pops in other areas may move if the destination's
  attractiveness exceeds a threshold. Movement is a deterministic assignment
  over sorted keys; the move is serialized.
- **Immigration**: unfilled slots create profiles; new pops are generated in
  proportion to the shortage, capped per area/tick. The RNG is seeded and its
  counter is serialized. Immigrants are added to the pool and the allocator is
  re-run for a bounded number of rounds.

Both are off by default in v1; the data model and JSON state already carry the
hooks (`migration`, `immigrationRounds`).

## 7. JSON state (versioned)

```json
{
  "schemaVersion": 2,
  "seed": 1337,
  "iteration": 0,
  "converged": true,
  "rng": { "algorithm": "splitmix64", "seed": 1337, "counter": 0 },
  "needTypes": [
    {
      "id": 2, "name": "Religion",
      "partitionBy": "religion",
      "serviceOccupationID": 12,
      "capacityPerWorker": 200.0,
      "perCapitaDemand": 0.5,
      "providerProfiles": [ { "religionID": 3 } ],
      "matrix": [ { "client": 3, "provider": 0, "weight": 1000000 } ]
    }
  ],
  "rules": [
    { "id": 1, "scope": {"type": "country", "id": 4},
      "occupationID": 14,
      "hard": {"races": [6], "religions": [3]},
      "soft": {"race": {"6": 1000000}} }
  ],
  "businesses": [
    { "id": 1, "name": "Northern Mines", "areaID": 12,
      "location": "rural", "supportValue": 10,
      "offers": [ {"occupationID": 6, "source": "fixed", "fixedCount": 200} ] }
  ],
  "population": [ "..." ],
  "derived": {
    "needs": [ {"needTypeID": 2, "partition": 3, "areaID": 12, "demand": 1000} ],
    "slots": [ {"id": 7, "areaID": 12, "occupationID": 12, "partition": 3,
                "providerProfile": {"religionID": 3}, "count": 5} ],
    "assignments": [ {"popKey": "..." , "slotID": 7, "quantity": 3} ],
    "unmet": [ {"slotID": 7, "quantity": 2, "reason": "no-qualified-workers"} ]
  }
}
```

All arrays are emitted in canonical order (by integer IDs / keys). Loading the
state and re-running the allocator with the same seed produces identical JSON
(modulo formatting).

## 8. Worked examples

### 8.1 Etrand nobles (flexible hard boundary)

- Fixed noble seats per region.
- `rule A`: country=Etrand, noble → hard `{Human, Titanist}`.
- `rule B`: region=Northern Mountains, noble → hard `{Dwarf, Dwarven}`.
- Resolution: A in Etrand generally, B in the Northern Mountains.

### 8.2 Dwarven mining (intentional bias)

- Mining slots: fixed or need-driven.
- `soft.race[Dwarf] = 3000000`, `soft.race[Elf] = 100000`, default `1000000`.
- No hard exclusion: an Elf can still mine if no Dwarf is available, but the
  capped largest-remainder allocation fills Dwarves proportionally more.

### 8.3 Food (no partitionality)

- `NeedType Food`, `partitionBy=None`, service occupation Farmer, matrix all
  ones, provider profile `any`.
- Every area's population generates food demand; any eligible farmer in the
  area can serve it.

### 8.4 Religion (hard partitionality)

- `NeedType Religion`, `partitionBy=Religion`, service occupation Clergyman.
- Matrix is the identity over religions; weight 0 for mismatches.
- A Titanist client bucket can only produce slots for `{religion=Titanist}`
  clergy. The hard rule additionally requires the clergyman to be Titanist.

### 8.5 Services / prostitution (soft partitionality)

- `NeedType Services`, `partitionBy=None`, service occupation Serviceman,
  provider profiles `{female, race=R}` for every R.
- Client rows are race buckets; matrix weights: own race = 100, Elf provider =
  150 for Humans/Orcs, others = 5.
- The matrix distributes each race's service demand over the female provider
  profiles, yielding e.g. "120 female Elven Servicemen", "40 female Human
  Servicemen" in an area. No sub-slot authoring is required: the provider
  profile *is* the slot. If the UI wants a flat occupation view, aggregate the
  slots by `(area, occupation)`; the profile is kept only for authoring and
  reproducibility.

## 9. Implementation plan

| Phase | Deliverable | Tests |
|-------|-------------|-------|
| 1 | `EmploymentScope`, `EmploymentConstraint`, `EmploymentBias`, `EmploymentRule`, `EmploymentRuleBook` + JSON | scope resolution (Etrand), bias math, JSON round-trip |
| 2 | `ProviderProfile`, `NeedType`, `ServiceMatrix`, `NeedRegistry` + JSON | food/religion/services matrices, integer quantization |
| 3 | `JobOffer`, reworked `Business` (+ JSON, migration from old `JobDemand`) | fixed vs need-driven offers, overrides |
| 4 | `WorkforceAllocator` + `EconomySimulation` (fixed-point, optional migration) + state JSON | determinism (same seed → same JSON), circularity, unmet demand |
| 5 | GUI/table models for rules/needs/businesses; simulation controls | manual + golden |

Phases 1 and 2 are pure data + deterministic helpers and can land without
touching the GUI. Phase 3 replaces `Business`/`JobDemand`; the GUI does not use
them today, so the blast radius is limited to the tests.

Phases 1-4 and the realistic golden scenario are implemented. The
`[economy-golden]` test replays the WoD per-table goldens through the
allocator and compares the complete `AllocationResult` JSON state
(`tests/data/economy_wod_expected.json`), in addition to the targeted unit
tests for rules, partitionality, bias, circularity and determinism.

## 10. Open decisions (need a call before phase 3/4)

1. **Trade scope**: closed economy per area, or a shared pool per region /
   country / global? Recommendation: per-area by default, configurable per
   need type, trade after the first allocator works.
2. **Occupation-dependent needs**: keep needs purely demographic in v1 (single
   pass), or enable the fixed-point loop immediately? Recommendation: single
   pass in v1, loop implemented behind a flag.
3. **Migration/immigration**: defer to phase 6, or include a simple "relocate
   unemployed pops to unfilled slots" stage in v1? Recommendation: defer
   immigration, include relocation as an optional off-by-default stage.
4. **Naming/API**: replace `JobDemand`/`Business` in place, or introduce
   `core/Economy/` and deprecate the old classes? Recommendation: new module,
   keep a thin compatibility layer for the old JSON shape.



