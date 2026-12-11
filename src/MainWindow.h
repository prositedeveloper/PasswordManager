#pragma once

#include "CryptoService.h"
#include "NetworkService.h"
#include "PasswordModel.h"
#include "PasswordRepository.h"

#include <QLineEdit>
#include <QMainWindow>
#include <QSettings>
#include <QStackedWidget>
#include <QTableView>
#include <memory>

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void addEntry();
    void editEntry();
    void deleteEntry();
    void exportData();
    void importData();
    void performHttpRequest();
    void sendUdpPacket();
    void saveSettings();

private:
    void setupUi();
    QWidget *createDashboard();
    QWidget *createPasswordsPage();
    QWidget *createNetworkPage();
    QWidget *createSettingsPage();
    bool unlock();
    void reloadEntries();
    void updateDashboard();
    void persistEntry(PasswordEntry entry);
    void showError(const QString &message);

    QSettings m_settings;
    CryptoService m_crypto;
    std::unique_ptr<PasswordRepository> m_repository;
    PasswordModel *m_model;
    QTableView *m_table;
    QLineEdit *m_search;
    QStackedWidget *m_stack;
    QLineEdit *m_httpUrl;
    QLineEdit *m_udpAddress;
    QLineEdit *m_udpPort;
    QLineEdit *m_udpPayload;
    QLineEdit *m_themeColor;
    NetworkService *m_network;
};
