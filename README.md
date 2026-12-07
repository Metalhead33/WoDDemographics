# QDemographics

Demographics editor for a world-building / simulation toolkit.

## Project layout

The repository is a qmake `SUBDIRS` project split into three parts:

| Directory | Target | Description |
|-----------|--------|-------------|
| `core/`   | `QDemographicsCore` (static library) | Data model (`core/Data`), table models (`core/Table`), resolvers and the GUI-free `Util` helpers. Depends on QtCore only. |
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
```

## Data files

The application reads and writes JSON or CBOR documents (`.json` / `.cbor`).

## Golden test data

`tests/data/` contains the per-table JSON fixtures exported by the application
(`agegroups.json`, `areas.json`, `countries.json`, `occupations.json`,
`pops.json`, `races.json`, `regions.json`, `religions.json`). They are embedded
into `QDemographicsTests` through `tests/data/goldens.qrc` and act as golden
files: the tests assert that the core model loads them, resolves every foreign
key and serialises them back to an identical JSON value tree.
