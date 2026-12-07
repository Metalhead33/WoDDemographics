# QDemographicsTests - Catch2 unit tests for the QDemographicsCore library.
#
# The tests only need QtCore (the core library is GUI-free). Catch2 v3 is
# provided by the system (dev-cpp/catch) and exposes two libraries:
#   Catch2Main - provides main() / the test runner
#   Catch2     - the test framework itself

QT += core
QT -= gui

CONFIG += c++17 console
CONFIG -= app_bundle

TEMPLATE = app
TARGET = QDemographicsTests

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/../core


SOURCES += \
    TestBusiness.cpp \
    TestDataClasses.cpp \
    TestEconomyAllocator.cpp \
    TestEconomyGoldens.cpp \
    TestEconomyNeeds.cpp \
    TestEconomyRules.cpp \
    TestGoldens.cpp \
    TestTables.cpp \
    TestUtil.cpp

HEADERS += \
    TestEconomyCommon.hpp \
    TestHelpers.hpp

# Golden data (the WoD demographics JSON documents) embedded into the binary.
RESOURCES += data/goldens.qrc

LIBS += -L$$OUT_PWD/../core -lQDemographicsCore
LIBS += -lCatch2Main -lCatch2
PRE_TARGETDEPS += $$OUT_PWD/../core/libQDemographicsCore.a
