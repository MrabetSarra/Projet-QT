QT       += core gui sql network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    calendardialog.cpp \
    chartstatsdialog.cpp \
    client.cpp \
    clientform.cpp \
    command.cpp \
    commandform.cpp \
    connection.cpp \
    emailservice.cpp \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    calendardialog.h \
    chartstatsdialog.h \
    client.h \
    clientform.h \
    command.h \
    commandform.h \
    connection.h \
    emailservice.h \
    mainwindow.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
