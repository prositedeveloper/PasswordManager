#include "LogService.h"
#include "MainWindow.h"

#include <QApplication>
#include <QStyleHints>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("PasswordManager");
    QCoreApplication::setOrganizationDomain("passwordmanager.local");
    QCoreApplication::setApplicationName("Vault");
    QCoreApplication::setApplicationVersion("1.0.0");

    LogService::initialize();
    LogService::info(QStringLiteral("Запуск Vault 1.0.0"));

    MainWindow window;
    window.show();
    return app.exec();
}
