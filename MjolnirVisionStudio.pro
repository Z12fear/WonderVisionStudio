QT += core gui widgets network

TEMPLATE = app
CONFIG += c++17
TARGET = MjolnirVisionStudio

SOURCES += \
    main.cpp \
    MainWindow.cpp \
    WonderVisionDevice.cpp \
    BuiltInDiagnosticsReader.cpp \
    AsrockRgbController.cpp

HEADERS += \
    MainWindow.h \
    WonderVisionDevice.h \
    BuiltInDiagnosticsReader.h \
    ThermalrightSystemMetrics.h \
    AsrockRgbController.h

win32 {
    LIBS += -lsetupapi -lwinusb -lwinhttp -lshell32 -luser32 -lole32 -loleaut32 -lwbemuuid -lpdh
}
