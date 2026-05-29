QT       += core gui printsupport network sql

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    main.cpp \
    sqlworker.cpp \
    tcpworker.cpp \
    userinformation.cpp \
    waveformdisplay.cpp \
    widget.cpp

HEADERS += \
    cmdflag.h \
    sqlworker.h \
    tcpworker.h \
    userinformation.h \
    waveformdisplay.h \
    widget.h

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    resource.qrc

CONFIG(debug, debug|release) {
    # Debug 模式：使用 libqcustomplotd2.a
    LIBS += -L$$PWD -lqcustomplotd2
} else {
    # Release 模式：使用 libqcustomplot2.a
    LIBS += -L$$PWD -lqcustomplot2
}
