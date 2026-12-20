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

/**
 * @file MainWindow.h
 * @brief Главное окно приложения-менеджера паролей.
 *
 * Назначение:
 *   Собирает и связывает между собой основные компоненты приложения:
 *   хранилище паролей (PasswordRepository + PasswordModel), сервис
 *   шифрования (CryptoService) и сетевые функции (NetworkService).
 *   Отвечает за отображение страниц интерфейса, обработку действий
 *   пользователя (добавление/редактирование/удаление записей, импорт/экспорт,
 *   сетевые запросы, настройки) и сохранение пользовательских настроек.
 *
 * Структура интерфейса:
 *   Центральный виджет — QStackedWidget (m_stack) со страницами:
 *     - Dashboard            — сводка по хранилищу (createDashboard).
 *     - Passwords            — таблица записей с поиском и кнопками CRUD
 *                              (createPasswordsPage).
 *     - Network              — отправка HTTP-запросов и UDP-пакетов
 *                              (createNetworkPage).
 *     - Settings             — настройки темы и параметров (createSettingsPage).
 *
 * Жизненный цикл:
 *   1. Конструктор вызывает setupUi() и создаёт страницы.
 *   2. unlock() — запрашивает мастер-пароль и инициализирует CryptoService;
 *      без успешной разблокировки доступ к хранилищу запрещён.
 *   3. reloadEntries() — перечитывает записи из репозитория и обновляет модель.
 *   4. updateDashboard() — пересчитывает статистику для Dashboard.
 *   5. persistEntry() — сохраняет одну запись через репозиторий.
 *
 * Потокобезопасность:
 *   Класс работает в UI-потоке; сетевые операции NetworkService
 *   должны быть асинхронными (сигналы/слоты), чтобы не блокировать окно.
 */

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
