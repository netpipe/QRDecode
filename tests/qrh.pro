QT += core gui widgets
CONFIG += c++14 console
TARGET = qrh
DEFINES += BARCODE
INCLUDEPATH += . ..
SOURCES += harness.cpp ../qrgen/QrCode.cpp
