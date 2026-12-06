QT += core gui qml quick quickcontrols2 sql testlib
CONFIG += c++20 testcase resources_big
TARGET = whereintheworld_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += ../src/app.h ../src/geodata.h ../src/hints.h ../src/localplayers.h ../src/mapitem.h ../src/players.h \
    ../src/projection.h ../src/quizsession.h ../src/records.h ../src/settings.h ../src/sound.h ../src/store.h \
    ../src/theme.h ../src/translator.h
SOURCES += whereintheworld_tests.cpp ../src/app.cpp ../src/geodata.cpp ../src/hints.cpp ../src/localplayers.cpp \
    ../src/mapitem.cpp ../src/projection.cpp ../src/quizsession.cpp ../src/settings.cpp ../src/sound.cpp \
    ../src/store.cpp ../src/theme.cpp ../src/translator.cpp
RESOURCES += ../src/data.qrc
