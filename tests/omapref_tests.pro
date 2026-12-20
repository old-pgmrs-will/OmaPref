QT += core gui quick quickcontrols2 testlib dbus
CONFIG += c++17 testcase
TARGET = omapref_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += ../src/backend.h ../src/cli.h ../src/runner.h ../src/settings.h ../src/theme.h ../src/translator.h
SOURCES += omapref_tests.cpp ../src/backend.cpp ../src/cli.cpp ../src/runner.cpp ../src/settings.cpp ../src/theme.cpp ../src/translator.cpp
RESOURCES += ../src/resources.qrc
