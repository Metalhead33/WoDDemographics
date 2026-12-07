# QDemographics - top-level SUBDIRS project.
#
# The application is split into three independent build units:
#   core  - the data model / table model library (QtCore only)
#   app   - the Qt Widgets GUI application
#   tests - Catch2 unit tests for the core library
#
# Build with:
#   qmake6 QDemographics.pro && make -j
# Run the tests with:
#   ./tests/QDemographicsTests

TEMPLATE = subdirs
CONFIG += ordered

SUBDIRS = \
    core \
    app \
    tests

app.depends = core
tests.depends = core
