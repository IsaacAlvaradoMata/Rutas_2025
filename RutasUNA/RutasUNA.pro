QT += core gui widgets

CONFIG += c++17
CONFIG -= app_bundle

TARGET = RutasUNA

INCLUDEPATH += include

SOURCES += \
    src/main.cpp \
    src/Application.cpp \
    src/DataManager.cpp \
    src/RouteGraph.cpp \
    src/StationBST.cpp \
    src/MainWindow.cpp \
    src/SidebarWidget.cpp \
    src/MapView.cpp

HEADERS += \
    include/Application.hpp \
    include/DataManager.hpp \
    include/RouteGraph.hpp \
    include/StationBST.hpp \
    include/Station.hpp \
    include/MainWindow.hpp \
    include/SidebarWidget.hpp \
    include/MapView.hpp

RESOURCES += resources.qrc
