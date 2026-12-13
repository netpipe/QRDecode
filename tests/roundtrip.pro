QT += core gui widgets
CONFIG += c++14 console
TARGET = roundtrip
DEFINES += BARCODE
INCLUDEPATH += . ..
SOURCES += roundtrip.cpp ../qrgen/QrCode.cpp
