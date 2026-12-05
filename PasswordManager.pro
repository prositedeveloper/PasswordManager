QT += widgets concurrent
CONFIG += c++17
CONFIG -= app_bundle

TARGET = PasswordManager
TEMPLATE = app

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    credential_delegate.cpp \
    drawingcanvas.cpp \
    animationwidgets.cpp \
    lab9textworker.cpp

HEADERS += \
    mainwindow.h \
    widgets.h \
    credential_delegate.h \
    drawingcanvas.h \
    animationwidgets.h \
    drawingshape.h \
    lab9textworker.h

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
