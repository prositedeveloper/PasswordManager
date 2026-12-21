#pragma once

#include "CryptoService.h"
#include "NetworkService.h"
#include "PasswordModel.h"
#include "PasswordRepository.h"

#include <QCloseEvent>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPushButton>
#include <QSettings>
#include <QStackedWidget>
#include <QTableView>
#include <QTimer>
#include <memory>

class QSystemTrayIcon;

/**
 * @file MainWindow.h
 * @brief Главное окно приложения-менеджера паролей.
 *
 * Назначение:
 *   Собирает и связывает компоненты приложения: хранилище, модель,
 *   шифрование, сеть и логирование. Предоставляет меню, панель
 *   инструментов, горячие клавиши и четыре страницы интерфейса.
 *
 * Жизненный цикл:
 *   1. setupUi() создаёт меню, тулбар и страницы.
 *   2. unlock() запрашивает мастер-пароль и инициализирует CryptoService.
 *   3. reloadEntries() загружает записи, updateDashboard() обновляет сводку.
 *   4. closeEvent() сохраняет настройки и пишет лог завершения.
 */

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void addEntry();
    void editEntry();
    void deleteEntry();
    void exportData();
    void importData();
    void performHttpRequest();
    void sendUdpPacket();
    void sendTcpPacket();
    void toggleTcpEchoServer();
    void saveSettings();
    void saveAll();
    void autosave();
    void checkReminders();
    void focusSearch();
    void showAbout();

private:
    void setupUi();
    void createMenuBar();
    void createToolBar();
    QWidget *createDashboard();
    QWidget *createPasswordsPage();
    QWidget *createNetworkPage();
    QWidget *createSettingsPage();
    bool unlock();
    void reloadEntries();
    void updateDashboard();
    void persistEntry(PasswordEntry entry);
    void applyTheme(const QString &accent);
    void showError(const QString &message);
    bool readPort(QLineEdit *field, quint16 &port, const QString &protocol);

    QSettings m_settings;
    CryptoService m_crypto;
    std::unique_ptr<PasswordRepository> m_repository;
    PasswordModel *m_model = nullptr;
    QTableView *m_table = nullptr;
    QLineEdit *m_search = nullptr;
    QComboBox *m_categoryFilter = nullptr;
    QComboBox *m_statusFilter = nullptr;
    QStackedWidget *m_stack = nullptr;
    QLineEdit *m_httpUrl = nullptr;
    QLineEdit *m_udpAddress = nullptr;
    QLineEdit *m_udpPort = nullptr;
    QLineEdit *m_udpPayload = nullptr;
    QLineEdit *m_tcpAddress = nullptr;
    QLineEdit *m_tcpPort = nullptr;
    QLineEdit *m_tcpPayload = nullptr;
    QPushButton *m_tcpServerButton = nullptr;
    QLineEdit *m_themeColor = nullptr;
    NetworkService *m_network = nullptr;
    QTimer *m_autosaveTimer = nullptr;
    QTimer *m_reminderTimer = nullptr;
    QSystemTrayIcon *m_tray = nullptr;
    QLabel *m_statusCount = nullptr;
};
