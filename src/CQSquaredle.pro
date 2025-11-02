TEMPLATE = app

TARGET = CQSquaredle

BUILD_DIR = $$PWD

DEPENDPATH += .

QT += widgets

QMAKE_CXXFLAGS += \
-std=c++17 \
-DBUILD_DIR=\"$$BUILD_DIR\"

MOC_DIR = .moc

CONFIG += debug

SOURCES += \
CQSquaredle.cpp \
CSpellTrie.cpp \

HEADERS += \
CQSquaredle.h \
CSpellTrie.h \

DESTDIR     = ../bin
OBJECTS_DIR = ../obj
LIB_DIR     = ../lib

INCLUDEPATH += \
. \
../include \
../../CSpell/include \
../../CFile/include \
../../CUtil/include \

unix:LIBS += \
-L$$LIB_DIR \
-L../../CSpell/lib \
-L../../CFile/lib \
-L../../CStrUtil/lib \
-L../../COS/lib \
-lCSpell -lCFile -lCStrUtil -lCOS \
