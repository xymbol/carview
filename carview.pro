QT += core gui qml quick quickcontrols2 quick3d network

CONFIG += c++17 release
TARGET = carview
TEMPLATE = app

HEADERS += \
    src/drive.h \
    src/theme.h \
    src/trail.h \
    src/units.h \
    src/translator.h

SOURCES += \
    src/main.cpp \
    src/drive.cpp \
    src/theme.cpp \
    src/trail.cpp \
    src/units.cpp \
    src/translator.cpp

RESOURCES += src/resources.qrc
