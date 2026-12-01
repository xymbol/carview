QT += core gui quick quick3d network testlib
CONFIG += c++17 testcase
TARGET = carview_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += ../src/drive.h ../src/trail.h ../src/units.h
SOURCES += carview_tests.cpp ../src/drive.cpp ../src/trail.cpp ../src/units.cpp
