#include "MainWindow.h"

#include <QApplication>
#include <QInputDialog>
#include <QLineEdit>
#include <QFont>
#include <QFontDatabase>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    if (app.arguments().size() != 2)
        return 2;

    QCoreApplication::setOrganizationName("PasswordManager");
    QCoreApplication::setOrganizationDomain("passwordmanager.local");
    QCoreApplication::setApplicationName("Vault");
    const QStringList families = QFontDatabase::families();
    const QString fontName = families.contains("Arial") ? "Arial"
                            : families.contains("DejaVu Sans") ? "DejaVu Sans"
                            : families.value(0);
    QApplication::setFont(QFont(fontName));
    QStandardPaths::setTestModeEnabled(true);

    QTemporaryDir settingsDirectory;
    if (!settingsDirectory.isValid())
        return 3;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope,
                       settingsDirectory.path());

    QTimer::singleShot(100, [] {
        auto *dialog = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
        if (!dialog)
            return;
        auto *lineEdit = dialog->findChild<QLineEdit *>();
        if (!lineEdit)
            return;
        lineEdit->setText("Screenshot-Test-Password!");
        dialog->accept();
    });

    MainWindow window;
    window.resize(1200, 760);
    window.show();

    const QString outputPath = app.arguments().at(1);
    QTimer::singleShot(800, [&app, &window, outputPath] {
        if (!window.grab().save(outputPath))
            app.exit(4);
        else
            app.quit();
    });
    return app.exec();
}
