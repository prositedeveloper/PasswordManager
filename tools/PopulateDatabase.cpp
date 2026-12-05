#include "CryptoService.h"
#include "PasswordRepository.h"

#include <QCoreApplication>
#include <QDir>
#include <QSettings>
#include <QStandardPaths>

#include <iostream>

namespace {
PasswordEntry makeEntry(const QString &title, const QString &username,
                        const QString &password, const QString &url,
                        const QString &category, const QString &notes,
                        CryptoService &crypto) {
    PasswordEntry entry;
    entry.title = title;
    entry.username = username;
    entry.password = QString::fromLatin1(crypto.encrypt(password.toUtf8()));
    entry.url = url;
    entry.category = category;
    entry.notes = notes;
    entry.createdAt = QDateTime::currentDateTimeUtc();
    entry.updatedAt = entry.createdAt;
    return entry;
}
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName("PasswordManager");
    QCoreApplication::setOrganizationDomain("passwordmanager.local");
    QCoreApplication::setApplicationName("Vault");

    std::string input;
    std::getline(std::cin, input);
    const QString masterPassword = QString::fromStdString(input);

    QSettings settings;
    QByteArray salt = QByteArray::fromBase64(
        settings.value("security/salt").toByteArray());
    QByteArray verification = QByteArray::fromBase64(
        settings.value("security/verification").toByteArray());
    if (salt.isEmpty() || verification.isEmpty()) {
        std::cerr << "Vault settings are missing\n";
        return 2;
    }

    CryptoService crypto;
    if (!crypto.initialize(masterPassword, salt)
        || crypto.decrypt(verification) != "Vault verification v1") {
        std::cerr << "Invalid master password\n";
        return 3;
    }

    const QString dataPath =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataPath);
    PasswordRepository repository(QDir(dataPath).filePath("passwords.sqlite"));
    if (!repository.open()) {
        std::cerr << "Database error: " << repository.lastError().toStdString() << '\n';
        return 4;
    }

    const QVector<PasswordEntry> existing = repository.loadAll();
    auto exists = [&existing](const QString &title) {
        for (const auto &entry : existing) {
            if (entry.title == title)
                return true;
        }
        return false;
    };

    QVector<PasswordEntry> entries;
    entries.append(makeEntry("Google", "demo@gmail.com", "Google-Test-2026!",
                             "https://google.com", "Work",
                             "Тестовая учетная запись Google", crypto));
    entries.append(makeEntry("GitHub", "student", "GitHub-Test-2026!",
                             "https://github.com", "Development",
                             "Тестовый аккаунт для демонстрации", crypto));
    entries.append(makeEntry("Outlook", "student@outlook.com", "Outlook-Test-2026!",
                             "https://outlook.com", "Email",
                             "Учебная почтовая запись", crypto));
    entries.append(makeEntry("Steam", "demo-player", "Steam-Test-2026!",
                             "https://store.steampowered.com", "Games",
                             "Демонстрационная игровая запись", crypto));
    entries.append(makeEntry("Wi-Fi Демо", "demo-network", "Wifi-Demo-2026!",
                             "192.168.1.1", "Network",
                             "Пароль тестовой сети", crypto));

    int added = 0;
    for (auto entry : entries) {
        if (exists(entry.title))
            continue;
        if (repository.insert(entry))
            ++added;
    }

    std::cout << "Added " << added << " test entries\n";
    return 0;
}
