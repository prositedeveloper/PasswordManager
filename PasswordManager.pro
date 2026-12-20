QT += core gui widgets sql network concurrent

CONFIG += c++17
CONFIG -= app_bundle

TARGET = PasswordManager
TEMPLATE = app

INCLUDEPATH += src \
    src/core \
    src/models \
    src/widgets \
    src/windows \
    src/storage \
    src/network \
    src/api

SOURCES += \
    src/main.cpp \
    src/windows/MainWindow.cpp \
    src/models/PasswordModel.cpp \
    src/storage/PasswordRepository.cpp \
    src/windows/PasswordEntryDialog.cpp \
    src/widgets/PasswordStrengthWidget.cpp \
    src/core/PasswordGenerator.cpp \
    src/core/CryptoService.cpp \
    src/core/LogService.cpp \
    src/core/ReminderService.cpp \
    src/api/ImportExportService.cpp \
    src/network/NetworkService.cpp

HEADERS += \
    src/models/PasswordEntry.h \
    src/windows/MainWindow.h \
    src/models/PasswordModel.h \
    src/storage/PasswordRepository.h \
    src/windows/PasswordEntryDialog.h \
    src/widgets/PasswordStrengthWidget.h \
    src/core/PasswordGenerator.h \
    src/core/CryptoService.h \
    src/core/LogService.h \
    src/core/ReminderService.h \
    src/api/ImportExportService.h \
    src/network/NetworkService.h

RESOURCES += resources/resources.qrc

win32 {
    CONFIG += windows
}

unix:!macx {
    target.path = /usr/local/bin
    INSTALLS += target
}
