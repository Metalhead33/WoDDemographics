# QDemographicsCore - data model and table model library.
#
# This library must stay independent of any GUI/CLI code. It only depends on
# QtCore (QObject, QJson*, QAbstractTableModel, ...), never on QtWidgets.

QT += core
QT -= gui

CONFIG += c++17 staticlib
CONFIG -= app_bundle

TEMPLATE = lib
TARGET = QDemographicsCore

DEFINES += QT_DEPRECATED_WARNINGS

# Consumers add `INCLUDEPATH += .../core` and include headers as
# "Data/...", "Table/...", "Resolver/...", "Util.hpp", "PointerRole.hpp".
INCLUDEPATH += $$PWD

SOURCES += \
    Data/AgeGroup.cpp \
    Data/Area.cpp \
    Data/Business.cpp \
    Data/Country.cpp \
    Data/JobDemand.cpp \
    Data/Occupation.cpp \
    Data/Pop.cpp \
    Data/Race.cpp \
    Data/Region.cpp \
    Data/Religion.cpp \
    Economy/EconomyTypes.cpp \
    Economy/EmploymentRule.cpp \
    Economy/JobOffer.cpp \
    Economy/NeedType.cpp \
    Economy/WorkforceAllocator.cpp \
    Table/AgeGroupTable.cpp \
    Table/AreaTable.cpp \
    Table/CountryTable.cpp \
    Table/OccupationTable.cpp \
    Table/PopDistributionTable.cpp \
    Table/PopTable.cpp \
    Table/RaceTable.cpp \
    Table/RegionTable.cpp \
    Table/ReligionTable.cpp \
    Util.cpp

HEADERS += \
    Data/AgeGroup.hpp \
    Data/Area.hpp \
    Data/Business.hpp \
    Data/Country.hpp \
    Data/JobDemand.hpp \
    Data/Occupation.hpp \
    Data/Pop.hpp \
    Data/Race.hpp \
    Data/Region.hpp \
    Data/Religion.hpp \
    Economy/EconomyTypes.hpp \
    Economy/EmploymentRule.hpp \
    Economy/JobOffer.hpp \
    Economy/NeedType.hpp \
    Economy/WorkforceAllocator.hpp \
    PointerRole.hpp \
    Resolver/Resolver.hpp \
    Table/AgeGroupTable.hpp \
    Table/AreaTable.hpp \
    Table/CountryTable.hpp \
    Table/OccupationTable.hpp \
    Table/PopDistributionTable.hpp \
    Table/PopTable.hpp \
    Table/RaceTable.hpp \
    Table/RegionTable.hpp \
    Table/ReligionTable.hpp \
    Util.hpp
