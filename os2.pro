# OS/2 build: the original game logic with a Qt Widgets front end
QT += core gui widgets multimedia
HEADERS += gamelogic.h gamesolver.h
SOURCES += os2/main.cpp gamelogic.cpp gamesolver.cpp
RESOURCES += os2/os2.qrc
