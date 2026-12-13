QT += core gui widgets
CONFIG += c++14
TARGET = qrdecoder
DEFINES += BARCODE
INCLUDEPATH += qrgen
SOURCES += main.cpp qrgen/QrCode.cpp
HEADERS += qrgen/QrCode.hpp qrgen/qrencode.h
