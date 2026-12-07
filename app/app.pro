# QDemographics - Qt Widgets GUI application.
#
# The application contains all GUI specific code (windows, dialogs, item
# delegates and the file-dialog based JSON/CBOR helpers) and links against the
# QDemographicsCore static library.

QT += core gui widgets

CONFIG += c++17
CONFIG -= app_bundle

TEMPLATE = app
TARGET = QDemographics

DEFINES += QT_DEPRECATED_WARNINGS

# Core library headers are included as "Data/...", "Table/...", "Util.hpp", ...
INCLUDEPATH += $$PWD/../core

SOURCES += \
    CheckboxDelegate.cpp \
    ComboBoxIdentifierDelegate.cpp \
    ComboBoxItemDelegate.cpp \
    MainWindow.cpp \
    PopGeneratorDialog.cpp \
    SpinboxDelegate.cpp \
    UtilDialogs.cpp \
    main.cpp

HEADERS += \
    CheckboxDelegate.hpp \
    ComboBoxIdentifierDelegate.hpp \
    ComboBoxItemDelegate.hpp \
    MainWindow.hpp \
    PopGeneratorDialog.hpp \
    SpinboxDelegate.hpp \
    UtilDialogs.hpp

FORMS += \
    MainWindow.ui \
    PopGeneratorDialog.ui

LIBS += -L$$OUT_PWD/../core -lQDemographicsCore
PRE_TARGETDEPS += $$OUT_PWD/../core/libQDemographicsCore.a
