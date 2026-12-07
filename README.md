# QDemographics

Demographics editor for a world-building / simulation toolkit.

## Project layout

The repository is a qmake `SUBDIRS` project split into three parts:

| Directory | Target | Description |
|-----------|--------|-------------|
| `core/`   | `QDemographicsCore` (static library) | Data model (`core/Data`), table models (`core/Table`), the deterministic economy module (`core/Economy`), resolvers and the GUI-free `Util` helpers. Depends on QtCore only. |
| `app/`    | `QDemographics` (executable) | Qt Widgets GUI: `MainWindow`, `PopGeneratorDialog`, the item delegates and the file-dialog based JSON/CBOR helpers (`UtilDialogs`). |
| `tests/`  | `QDemographicsTests` (executable) | Catch2 unit-test fixture for the core library. |

The dependency direction is `app -> core` and `tests -> core`; the core library
never depends on any GUI code.

## Requirements

- Qt 6 (build with `qmake6`; Qt 5.15 should also work)
- A C++17 compiler
- Catch2 3.x (`dev-cpp/catch`, e.g. `=dev-cpp/catch-3.15.3`, which provides
  `libCatch2Main`, `libCatch2` and the `<catch2/...>` headers)

## Building

Out-of-source:

```sh
mkdir -p build && cd build
qmake6 ../QDemographics.pro
make -j"$(nproc)"
```

This produces:

- `core/libQDemographicsCore.a`
- `app/QDemographics`
- `tests/QDemographicsTests`

## Running the tests

```sh
./tests/QDemographicsTests
# or a subset by tag/name:
./tests/QDemographicsTests "[data]"
./tests/QDemographicsTests "[table]"
./tests/QDemographicsTests "[golden]"
./tests/QDemographicsTests "[economy]"
```

## Economy module (`core/Economy`)

The workforce allocation model is a deterministic, integer-arithmetic pipeline:

- `EmploymentRule` / `EmploymentRuleBook` — scoped hard boundaries plus soft
  bias (global/country/region/area; the most specific scope wins).
- `NeedType` / `ServiceMatrix` / `NeedRegistry` — demand types and one unified
  compatibility matrix: weight `0` is hard partitionality, positive weights are
  soft client preferences, a missing row is "don't care".
- `JobOffer` / `Business` / `BusinessRegistry` — fixed institutional slots and
  need-driven service slots.
- `WorkforceAllocator` — computes needs from the full population, builds slots,
  applies hard rules and soft bias, and allocates workers with capped
  largest-remainder integer arithmetic. The `AllocationResult` (needs, slots,
  assignments, unmet demand, remaining pool, iteration/convergence, seed)
  serializes to and from JSON.

Circularity is resolved by computing per-capita needs over the whole population:
assigning a role never changes the demand a person generates. Optional
occupation-dependent needs use a bounded, deterministic fixed-point loop.
Immigration/migration hooks are described in `docs/economy-redesign.md` but are
not enabled in v1.

The legacy global `Business`/`JobDemand` classes in `core/Data` are retained for
the old JSON shape; new code should use `Economy::Business` / `Economy::JobOffer`.

## Data files

The application reads and writes JSON or CBOR documents (`.json` / `.cbor`).

## Golden test data

`tests/data/` contains the per-table JSON fixtures exported by the application
(`agegroups.json`, `areas.json`, `countries.json`, `occupations.json`,
`pops.json`, `races.json`, `regions.json`, `religions.json`). They are embedded
into `QDemographicsTests` through `tests/data/goldens.qrc` and act as golden
files: the tests assert that the core model loads them, resolves every foreign
key and serialises them back to an identical JSON value tree.

The economy module adds `tests/data/economy_wod.json` (scenario: needs, scoped
rules, businesses) and `tests/data/economy_wod_expected.json` (the canonical
`AllocationResult` state). The `[economy-golden]` test loads the per-table
goldens, runs the deterministic allocator, checks population conservation and
compares the full state to the expected fixture. If the expected file is absent
it is generated on the first run (or set `QD_WRITE_ECONOMY_GOLDEN=1` to refresh
it).
