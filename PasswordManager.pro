QT += core gui widgets sql network concurrent

CONFIG += c++20
CONFIG -= app_bundle

TARGET = PasswordManager
TEMPLATE = app

INCLUDEPATH += src

SOURCES += \
    src/main.cpp \
    src/MainWindow.cpp \
    src/PasswordModel.cpp \
    src/PasswordRepository.cpp \
    src/PasswordEntryDialog.cpp \
    src/PasswordStrengthWidget.cpp \
    src/PasswordGenerator.cpp \
    src/CryptoService.cpp \
    src/ImportExportService.cpp \
    src/NetworkService.cpp

HEADERS += \
    src/PasswordEntry.h \
    src/MainWindow.h \
    src/PasswordModel.h \
    src/PasswordRepository.h \
    src/PasswordEntryDialog.h \
    src/PasswordStrengthWidget.h \
    src/PasswordGenerator.h \
    src/CryptoService.h \
    src/ImportExportService.h \
    src/NetworkService.h

win32 {
    CONFIG += windows
}

unix:!macx {
    target.path = /usr/local/bin
    INSTALLS += target
}
