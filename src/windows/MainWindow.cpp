#include "MainWindow.h"

#include "ImportExportService.h"
#include "LogService.h"
#include "PasswordEntryDialog.h"
#include "PasswordStrengthWidget.h"
#include "ReminderService.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QInputDialog>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSet>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStringList>
#include <QSystemTrayIcon>
#include <QToolBar>
#include <QVBoxLayout>
#include <algorithm>
#include <array>

namespace {
constexpr auto SALT_KEY = "security/salt";
constexpr auto VERIFICATION_KEY = "security/verification";
constexpr auto THEME_KEY = "appearance/accent";
constexpr auto HTTP_URL_KEY = "network/httpUrl";
constexpr auto UDP_ADDRESS_KEY = "network/udpAddress";
constexpr auto UDP_PORT_KEY = "network/udpPort";
constexpr auto AUTOSAVE_INTERVAL_MS = 60 * 1000;      // ЛР 3: автосохранение раз в минуту
constexpr auto REMINDER_CHECK_INTERVAL_MS = 5 * 60 * 1000; // проверка напоминаний раз в 5 минут
constexpr auto REMINDER_STARTUP_DELAY_MS = 2000;      // первая проверка через 2 с после запуска
constexpr int WINDOW_WIDTH = 1180;
constexpr int WINDOW_HEIGHT = 760;
constexpr int SIDEBAR_WIDTH = 220;
constexpr int DEMO_STRENGTH_SCORE = 85;
constexpr int MAX_UNLOCK_ATTEMPTS = 3;
constexpr int MIN_MASTER_PASSWORD_LENGTH = 8;
constexpr auto VERIFICATION_PHRASE = "Vault verification v1";

QPushButton *navButton(const QString &text) {
    auto *button = new QPushButton(text);
    button->setCheckable(true);
    button->setMinimumHeight(46);
    button->setObjectName("navButton");
    return button;
}
} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_model(new PasswordModel(this)) {
    setWindowTitle(tr("Vault — Менеджер паролей"));
    setWindowIcon(QIcon(QStringLiteral(":/icons/app.svg")));
    resize(WINDOW_WIDTH, WINDOW_HEIGHT);
    setupUi();

    if (!unlock()) {
        QTimer::singleShot(0, this, &QWidget::close);
        return;
    }

    const QString dataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataPath);
    m_repository = std::make_unique<PasswordRepository>(
        QDir(dataPath).filePath(QStringLiteral("passwords.sqlite")));
    if (!m_repository->open()) {
        showError(tr("Не удалось открыть базу данных: %1").arg(m_repository->lastError()));
        return;
    }
    reloadEntries();

    // ЛР 3: периодическое автосохранение настроек и состояния хранилища.
    m_autosaveTimer = new QTimer(this);
    m_autosaveTimer->setInterval(AUTOSAVE_INTERVAL_MS);
    connect(m_autosaveTimer, &QTimer::timeout, this, &MainWindow::autosave);
    m_autosaveTimer->start();

    // ЛР 4: уведомления об устаревших паролях через системный трей.
    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        m_tray = new QSystemTrayIcon(QIcon(QStringLiteral(":/icons/app.svg")), this);
        m_tray->setToolTip(windowTitle());
        m_tray->show();
    }
    m_reminderTimer = new QTimer(this);
    m_reminderTimer->setInterval(REMINDER_CHECK_INTERVAL_MS);
    connect(m_reminderTimer, &QTimer::timeout, this, &MainWindow::checkReminders);
    m_reminderTimer->start();
    QTimer::singleShot(REMINDER_STARTUP_DELAY_MS, this, &MainWindow::checkReminders);

    LogService::info(tr("Хранилище открыто, автосохранение и напоминания запущены"));
}

// Обрабатывает закрытие окна: сохраняет данные и настройки.
void MainWindow::closeEvent(QCloseEvent *event) {
    saveAll();
    LogService::info(tr("Завершение работы приложения"));
    QMainWindow::closeEvent(event);
}

// Создаёт интерфейс и связывает сигналы со слотами.
void MainWindow::setupUi() {
    createMenuBar();
    createToolBar();

    auto *central = new QWidget;
    auto *mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    auto *sidebar = new QWidget;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(SIDEBAR_WIDTH);
    auto *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(18, 24, 18, 18);
    sidebarLayout->setSpacing(8);

    auto *brand = new QLabel(tr("VAULT"));
    brand->setObjectName("brand");
    auto *subtitle = new QLabel(tr("Защищённый парольный сейф"));
    subtitle->setObjectName("subtitle");
    sidebarLayout->addWidget(brand);
    sidebarLayout->addWidget(subtitle);
    sidebarLayout->addSpacing(24);

    auto *dashboardButton = navButton(tr("Обзор"));
    auto *passwordsButton = navButton(tr("Пароли"));
    auto *networkButton = navButton(tr("Сеть"));
    auto *settingsButton = navButton(tr("Настройки"));
    dashboardButton->setChecked(true);

    sidebarLayout->addWidget(dashboardButton);
    sidebarLayout->addWidget(passwordsButton);
    sidebarLayout->addWidget(networkButton);
    sidebarLayout->addWidget(settingsButton);
    sidebarLayout->addStretch();

    auto *footer = new QLabel(tr("AES-уровень защиты\nChaCha20-Poly1305 style"));
    footer->setObjectName("footer");
    sidebarLayout->addWidget(footer);

    m_stack = new QStackedWidget;
    m_stack->addWidget(createDashboard());
    m_stack->addWidget(createPasswordsPage());
    m_stack->addWidget(createNetworkPage());
    m_stack->addWidget(createSettingsPage());

    connect(dashboardButton, &QPushButton::clicked, this, [this] { m_stack->setCurrentIndex(0); });
    connect(passwordsButton, &QPushButton::clicked, this, [this] { m_stack->setCurrentIndex(1); });
    connect(networkButton, &QPushButton::clicked, this, [this] { m_stack->setCurrentIndex(2); });
    connect(settingsButton, &QPushButton::clicked, this, [this] { m_stack->setCurrentIndex(3); });

    const std::array<QPushButton *, 4> navButtons{
        dashboardButton, passwordsButton, networkButton, settingsButton
    };
    for (auto *button : navButtons) {
        connect(button, &QPushButton::clicked, this, [button, navButtons] {
            for (auto *other : navButtons)
                other->setChecked(other == button);
        });
    }

    mainLayout->addWidget(sidebar);
    mainLayout->addWidget(m_stack);
    setCentralWidget(central);

    m_statusCount = new QLabel(tr("Записей: 0"));
    statusBar()->addPermanentWidget(m_statusCount);
    statusBar()->showMessage(tr("Готово"));

    applyTheme(m_settings.value(THEME_KEY, QStringLiteral("#22d3ee")).toString());
}

// Формирует меню приложения.
void MainWindow::createMenuBar() {
    auto *fileMenu = menuBar()->addMenu(tr("Файл"));
    fileMenu->addAction(QIcon(QStringLiteral(":/icons/app.svg")),
                        tr("Добавить запись"), QKeySequence::New,
                        this, &MainWindow::addEntry);
    fileMenu->addAction(tr("Импорт JSON/XML"), this, &MainWindow::importData);
    fileMenu->addAction(tr("Экспорт JSON/XML"), this, &MainWindow::exportData);
    fileMenu->addSeparator();
    fileMenu->addAction(tr("Сохранить"), QKeySequence::Save,
                        this, &MainWindow::saveAll);
    fileMenu->addSeparator();
    fileMenu->addAction(tr("Выход"), QKeySequence::Quit,
                        this, &QWidget::close);

    auto *editMenu = menuBar()->addMenu(tr("Правка"));
    editMenu->addAction(tr("Изменить"), this, &MainWindow::editEntry);
    editMenu->addAction(tr("Удалить"), QKeySequence::Delete,
                        this, &MainWindow::deleteEntry);
    editMenu->addAction(tr("Найти"), QKeySequence::Find,
                        this, &MainWindow::focusSearch);

    auto *viewMenu = menuBar()->addMenu(tr("Вид"));
    viewMenu->addAction(tr("Обзор"), this, [this] { m_stack->setCurrentIndex(0); });
    viewMenu->addAction(tr("Пароли"), this, [this] { m_stack->setCurrentIndex(1); });
    viewMenu->addAction(tr("Сеть"), this, [this] { m_stack->setCurrentIndex(2); });
    viewMenu->addAction(tr("Настройки"), this, [this] { m_stack->setCurrentIndex(3); });

    auto *helpMenu = menuBar()->addMenu(tr("Справка"));
    helpMenu->addAction(tr("О программе"), this, &MainWindow::showAbout);
}

// Формирует панель инструментов и строку фильтров.
void MainWindow::createToolBar() {
    auto *bar = addToolBar(tr("Основные действия"));
    bar->setObjectName("mainToolBar");
    bar->addAction(QIcon(QStringLiteral(":/icons/app.svg")),
                   tr("Добавить"), this, &MainWindow::addEntry);
    bar->addAction(tr("Изменить"), this, &MainWindow::editEntry);
    bar->addAction(tr("Удалить"), this, &MainWindow::deleteEntry);
    bar->addSeparator();
    bar->addAction(tr("Импорт"), this, &MainWindow::importData);
    bar->addAction(tr("Экспорт"), this, &MainWindow::exportData);
    bar->addSeparator();
    bar->addAction(tr("Найти"), this, &MainWindow::focusSearch);
}

// Применяет акцентный цвет и таблицу стилей.
void MainWindow::applyTheme(const QString &accent) {
    QFile file(QStringLiteral(":/styles/dark.qss"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;
    const QString style = QString::fromUtf8(file.readAll()).arg(accent);
    qApp->setStyleSheet(style);
}

QWidget *MainWindow::createDashboard() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(36, 34, 36, 34);
    layout->setSpacing(18);
    auto *title = new QLabel(tr("Добро пожаловать в Vault"));
    title->setObjectName("pageTitle");
    auto *subtitle = new QLabel(tr("Сводка безопасности и состояние локального хранилища"));
    subtitle->setObjectName("pageSubtitle");
    layout->addWidget(title);
    layout->addWidget(subtitle);

    auto *cards = new QHBoxLayout;
    for (const auto &text : {tr("Записей"), tr("Категорий"), tr("Статус базы")}) {
        auto *card = new QGroupBox(text);
        card->setMinimumHeight(120);
        auto *cardLayout = new QVBoxLayout(card);
        auto *value = new QLabel("0");
        value->setObjectName(text);
        value->setStyleSheet("font-size:24pt;font-weight:800;");
        cardLayout->addWidget(value);
        cards->addWidget(card);
    }
    layout->addLayout(cards);

    auto *security = new QGroupBox(tr("Состояние защиты"));
    auto *securityLayout = new QVBoxLayout(security);
    auto *strength = new PasswordStrengthWidget;
    strength->animateToScore(DEMO_STRENGTH_SCORE);
    securityLayout->addWidget(strength);
    securityLayout->addWidget(new QLabel(tr("Данные шифруются локально с PBKDF2 и ChaCha20/HMAC.")));
    layout->addWidget(security);
    layout->addStretch();
    return page;
}

QWidget *MainWindow::createPasswordsPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(36, 34, 36, 34);
    layout->setSpacing(14);
    auto *title = new QLabel(tr("Менеджер паролей"));
    title->setObjectName("pageTitle");
    layout->addWidget(title);

    auto *filterRow = new QHBoxLayout;
    m_search = new QLineEdit;
    m_search->setPlaceholderText(tr("Поиск (Ctrl+F): название, логин, сайт..."));
    m_categoryFilter = new QComboBox;
    m_categoryFilter->setMinimumWidth(160);
    m_categoryFilter->addItem(tr("Все категории"), QString());
    m_statusFilter = new QComboBox;
    m_statusFilter->setMinimumWidth(140);
    m_statusFilter->addItem(tr("Все статусы"), QString());
    // Фильтр читает itemData(), поэтому для каждого статуса задаём те же данные,
    // что и отображаемый текст (addItems() оставляет данные пустыми).
    for (const QString &status : PasswordEntry::statuses())
        m_statusFilter->addItem(status, status);

    // Задаём контраст прямо в коде: не зависит от кэша ресурсов Qt Creator.
    const QString accent = m_settings.value(THEME_KEY, QStringLiteral("#22d3ee")).toString();
    const QString comboStyle = QStringLiteral(
        "QComboBox { color:#ffffff; background:#111d2e; }"
        "QComboBox QAbstractItemView { color:#ffffff; background:#111d2e; }"
        "QComboBox QAbstractItemView::item { color:#ffffff; min-height:24px; }"
        "QComboBox QAbstractItemView::item:selected { background:")
        + accent + QStringLiteral("; color:#07111f; }");
    m_categoryFilter->setStyleSheet(comboStyle);
    m_statusFilter->setStyleSheet(comboStyle);

    filterRow->addWidget(m_search, 1);
    filterRow->addWidget(m_categoryFilter);
    filterRow->addWidget(m_statusFilter);
    layout->addLayout(filterRow);

    auto *toolbar = new QHBoxLayout;

    auto *addButton = new QPushButton(tr("+ Добавить"));
    auto *editButton = new QPushButton(tr("Изменить"));
    editButton->setObjectName("secondary");
    auto *deleteButton = new QPushButton(tr("Удалить"));
    deleteButton->setObjectName("secondary");
    auto *copyButton = new QPushButton(tr("Копировать пароль"));
    copyButton->setObjectName("secondary");
    toolbar->addWidget(addButton);
    toolbar->addWidget(editButton);
    toolbar->addWidget(deleteButton);
    toolbar->addWidget(copyButton);
    layout->addLayout(toolbar);

    m_table = new QTableView;
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    m_table->setSortingEnabled(true);
    m_table->sortByColumn(PasswordModel::Updated, Qt::DescendingOrder);
    m_table->setColumnHidden(PasswordModel::Password, false);
    // Явные ширины: категория и статус не должны обрезаться при 7 столбцах.
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(PasswordModel::Title,
                                                      QHeaderView::Stretch);
    m_table->setColumnWidth(PasswordModel::Username, 140);
    m_table->setColumnWidth(PasswordModel::Password, 110);
    m_table->setColumnWidth(PasswordModel::Url, 170);
    m_table->setColumnWidth(PasswordModel::Category, 160);
    m_table->setColumnWidth(PasswordModel::Status, 120);
    m_table->setColumnWidth(PasswordModel::Updated, 140);
    layout->addWidget(m_table);

    auto *actions = new QHBoxLayout;
    auto *importButton = new QPushButton(tr("Импорт JSON/XML"));
    importButton->setObjectName("secondary");
    auto *exportButton = new QPushButton(tr("Экспорт JSON/XML"));
    exportButton->setObjectName("secondary");
    actions->addStretch();
    actions->addWidget(importButton);
    actions->addWidget(exportButton);
    layout->addLayout(actions);

    connect(m_search, &QLineEdit::textChanged, m_model, &PasswordModel::setFilter);
    connect(m_categoryFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) {
                m_model->setCategoryFilter(m_categoryFilter->currentData().toString());
            });
    connect(m_statusFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) {
                m_model->setStatusFilter(m_statusFilter->currentData().toString());
            });
    connect(addButton, &QPushButton::clicked, this, &MainWindow::addEntry);
    connect(editButton, &QPushButton::clicked, this, &MainWindow::editEntry);
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::deleteEntry);
    connect(copyButton, &QPushButton::clicked, this, [this] {
        const auto entry = m_model->entryAt(m_table->currentIndex().row());
        if (!entry.password.isEmpty()) {
            QApplication::clipboard()->setText(entry.password);
            statusBar()->showMessage(tr("Пароль скопирован в буфер"), 3000);
            LogService::info(tr("Пароль скопирован в буфер"));
        }
    });
    connect(importButton, &QPushButton::clicked, this, &MainWindow::importData);
    connect(exportButton, &QPushButton::clicked, this, &MainWindow::exportData);
    connect(m_table, &QTableView::doubleClicked, this, &MainWindow::editEntry);
    return page;
}

QWidget *MainWindow::createNetworkPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(36, 34, 36, 34);
    layout->setSpacing(16);
    auto *title = new QLabel(tr("Сетевые инструменты"));
    title->setObjectName("pageTitle");
    layout->addWidget(title);

    auto *httpBox = new QGroupBox(tr("HTTP-запрос"));
    auto *httpLayout = new QHBoxLayout(httpBox);
    m_httpUrl = new QLineEdit(m_settings.value(HTTP_URL_KEY,
        QStringLiteral("https://jsonplaceholder.typicode.com/todos/1")).toString());
    auto *httpButton = new QPushButton(tr("Получить JSON"));
    httpLayout->addWidget(m_httpUrl, 1);
    httpLayout->addWidget(httpButton);

    auto *udpBox = new QGroupBox(tr("UDP-пакет"));
    auto *udpLayout = new QHBoxLayout(udpBox);
    m_udpAddress = new QLineEdit(m_settings.value(UDP_ADDRESS_KEY,
                                                  QStringLiteral("127.0.0.1")).toString());
    m_udpPort = new QLineEdit(m_settings.value(UDP_PORT_KEY, QStringLiteral("5555")).toString());
    m_udpPayload = new QLineEdit(tr("Vault ping"));
    auto *udpButton = new QPushButton(tr("Отправить"));
    udpLayout->addWidget(m_udpAddress);
    udpLayout->addWidget(m_udpPort);
    udpLayout->addWidget(m_udpPayload, 1);
    udpLayout->addWidget(udpButton);

    auto *tcpBox = new QGroupBox(tr("TCP-сообщение"));
    auto *tcpLayout = new QHBoxLayout(tcpBox);
    m_tcpAddress = new QLineEdit(m_settings.value(UDP_ADDRESS_KEY,
                                                  QStringLiteral("127.0.0.1")).toString());
    m_tcpPort = new QLineEdit(QStringLiteral("5556"));
    m_tcpPayload = new QLineEdit(tr("Vault TCP ping"));
    auto *tcpButton = new QPushButton(tr("Отправить"));
    m_tcpServerButton = new QPushButton(tr("Запустить эхо-сервер"));
    m_tcpServerButton->setObjectName("secondary");
    tcpLayout->addWidget(m_tcpAddress);
    tcpLayout->addWidget(m_tcpPort);
    tcpLayout->addWidget(m_tcpPayload, 1);
    tcpLayout->addWidget(tcpButton);
    tcpLayout->addWidget(m_tcpServerButton);

    auto *output = new QPlainTextEdit;
    output->setReadOnly(true);
    output->setPlaceholderText(tr("Ответы HTTP, UDP и TCP появятся здесь..."));

    layout->addWidget(httpBox);
    layout->addWidget(udpBox);
    layout->addWidget(tcpBox);
    layout->addWidget(output, 1);

    m_network = new NetworkService(this);
    connect(httpButton, &QPushButton::clicked, this, &MainWindow::performHttpRequest);
    connect(udpButton, &QPushButton::clicked, this, &MainWindow::sendUdpPacket);
    connect(tcpButton, &QPushButton::clicked, this, &MainWindow::sendTcpPacket);
    connect(m_tcpServerButton, &QPushButton::clicked,
            this, &MainWindow::toggleTcpEchoServer);
    connect(m_network, &NetworkService::httpFinished, this, [output](const QByteArray &data) {
        output->setPlainText(QString::fromUtf8(data));
    });
    connect(m_network, &NetworkService::httpFailed, this, [output](const QString &message) {
        output->setPlainText(tr("HTTP ошибка: %1").arg(message));
    });
    connect(m_network, &NetworkService::udpSent, this, [output](const QString &message) {
        output->appendPlainText(message);
    });
    connect(m_network, &NetworkService::udpFailed, this, [output](const QString &message) {
        output->appendPlainText(tr("UDP ошибка: %1").arg(message));
    });
    connect(m_network, &NetworkService::tcpSent, this, [output](const QString &message) {
        output->appendPlainText(message);
    });
    connect(m_network, &NetworkService::tcpFailed, this, [output](const QString &message) {
        output->appendPlainText(tr("TCP ошибка: %1").arg(message));
    });
    connect(m_network, &NetworkService::tcpServerStateChanged, this,
            [output](const QString &message) {
                output->appendPlainText(message);
            });
    connect(m_network, &NetworkService::tcpMessageReceived, this,
            [output](const QString &message) {
                output->appendPlainText(tr("TCP эхо: %1").arg(message));
            });
    return page;
}

QWidget *MainWindow::createSettingsPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(36, 34, 36, 34);
    layout->setSpacing(16);
    auto *title = new QLabel(tr("Настройки"));
    title->setObjectName("pageTitle");
    layout->addWidget(title);

    auto *form = new QGroupBox(tr("Интерфейс"));
    auto *formLayout = new QFormLayout(form);
    m_themeColor = new QLineEdit(m_settings.value(THEME_KEY,
                                                  QStringLiteral("#22d3ee")).toString());
    formLayout->addRow(tr("Акцентный цвет"), m_themeColor);
    layout->addWidget(form);

    auto *security = new QGroupBox(tr("Безопасность"));
    auto *securityLayout = new QVBoxLayout(security);
    securityLayout->addWidget(new QLabel(tr("Мастер-пароль используется для шифрования всех записей.")));
    securityLayout->addWidget(new QLabel(tr("База данных: AppDataLocation/passwords.sqlite")));
    securityLayout->addWidget(new QLabel(tr("Лог: AppDataLocation/vault.log")));
    layout->addWidget(security);
    layout->addStretch();

    auto *save = new QPushButton(tr("Сохранить настройки"));
    connect(save, &QPushButton::clicked, this, &MainWindow::saveSettings);
    layout->addWidget(save, 0, Qt::AlignRight);
    return page;
}

// Проверяет мастер-пароль и расшифровывает хранилище.
bool MainWindow::unlock() {
    QByteArray salt = QByteArray::fromBase64(m_settings.value(SALT_KEY).toByteArray());
    QByteArray verification = QByteArray::fromBase64(
        m_settings.value(VERIFICATION_KEY).toByteArray());
    if (salt.isEmpty()) {
        salt = CryptoService::createSalt();
        bool ok = false;
        const QString password = QInputDialog::getText(
            this, tr("Первый запуск"), tr("Создайте мастер-пароль:"),
            QLineEdit::Password, {}, &ok);
        if (!ok || password.size() < MIN_MASTER_PASSWORD_LENGTH) {
            QMessageBox::warning(this, tr("Мастер-пароль"),
                                 tr("Пароль должен содержать не менее 8 символов."));
            return false;
        }
        m_crypto.initialize(password, salt);
        verification = m_crypto.encrypt(QByteArray(VERIFICATION_PHRASE));
        m_settings.setValue(SALT_KEY, salt.toBase64());
        m_settings.setValue(VERIFICATION_KEY, verification.toBase64());
        m_settings.sync();
        LogService::info(tr("Создан новый мастер-пароль"));
        return true;
    }

    for (int attempt = 0; attempt < MAX_UNLOCK_ATTEMPTS; ++attempt) {
        bool ok = false;
        const QString password = QInputDialog::getText(
            this, tr("Разблокировка"), tr("Введите мастер-пароль:"),
            QLineEdit::Password, {}, &ok);
        if (!ok)
            return false;
        m_crypto.initialize(password, salt);
        if (m_crypto.decrypt(verification) == QByteArray(VERIFICATION_PHRASE)) {
            LogService::info(tr("Хранилище разблокировано"));
            return true;
        }
        QMessageBox::warning(this, tr("Ошибка"), tr("Неверный мастер-пароль."));
        LogService::warning(tr("Неудачная попытка разблокировки"));
    }
    LogService::error(tr("Превышено число попыток разблокировки"));
    return false;
}

// Загружает записи из SQLite в модель.
void MainWindow::reloadEntries() {
    QVector<PasswordEntry> entries;
    int skipped = 0;
    for (auto entry : m_repository->loadAll()) {
        const QByteArray encrypted = entry.password.toLatin1();
        const QByteArray plain = encrypted.isEmpty() ? QByteArray() : m_crypto.decrypt(encrypted);
        if (!encrypted.isEmpty() && plain.isEmpty()) {
            ++skipped; // повреждённый payload не попадает в модель
            continue;
        }
        entry.password = QString::fromUtf8(plain);
        if (entry.isValid())
            entries.append(entry);
    }
    m_model->setEntries(entries);
    updateDashboard();
    LogService::info(tr("Загружено записей: %1, пропущено повреждённых: %2")
                         .arg(entries.size()).arg(skipped));
    if (skipped > 0)
        statusBar()->showMessage(tr("Пропущено повреждённых записей: %1").arg(skipped), 5000);
}

// Обновляет счётчики и панель дашборда.
void MainWindow::updateDashboard() {
    const auto cards = findChildren<QLabel *>();
    QSet<QString> categories;
    for (const auto &entry : m_model->entries())
        categories.insert(entry.category);

    for (auto *label : cards) {
        if (label->objectName() == tr("Записей"))
            label->setText(QString::number(m_model->entries().size()));
        else if (label->objectName() == tr("Категорий"))
            label->setText(QString::number(categories.size()));
        else if (label->objectName() == tr("Статус базы"))
            label->setText(tr("OK"));
    }

    // Фильтр по категории: сохраняем выбранное значение при обновлении списка.
    const QString selected = m_categoryFilter->currentData().toString();
    QStringList values(categories.cbegin(), categories.cend());
    std::sort(values.begin(), values.end());
    m_categoryFilter->blockSignals(true);
    m_categoryFilter->clear();
    m_categoryFilter->addItem(tr("Все категории"), QString());
    for (const auto &category : values)
        m_categoryFilter->addItem(category, category);
    const int index = m_categoryFilter->findData(selected);
    m_categoryFilter->setCurrentIndex(index >= 0 ? index : 0);
    m_categoryFilter->blockSignals(false);

    m_statusCount->setText(tr("Записей: %1").arg(m_model->entries().size()));
}

// Открывает форму добавления записи.
void MainWindow::addEntry() {
    PasswordEntryDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted)
        persistEntry(dialog.entry());
}

// Открывает форму редактирования выбранной записи.
void MainWindow::editEntry() {
    const auto entry = m_model->entryAt(m_table->currentIndex().row());
    if (entry.id < 0)
        return;
    PasswordEntryDialog dialog(this);
    dialog.setEntry(entry);
    if (dialog.exec() == QDialog::Accepted)
        persistEntry(dialog.entry());
}

// Добавляет или обновляет запись в БД и модели.
void MainWindow::persistEntry(PasswordEntry entry) {
    const QString plainPassword = entry.password;
    entry.password = QString::fromLatin1(m_crypto.encrypt(plainPassword.toUtf8()));
    bool ok = entry.id < 0 ? m_repository->insert(entry) : m_repository->update(entry);
    if (!ok) {
        showError(m_repository->lastError());
        return;
    }
    entry.password = plainPassword;
    m_model->upsert(entry);
    updateDashboard();
    LogService::info(entry.id < 0 ? tr("Добавлена запись: %1").arg(entry.title)
                                  : tr("Обновлена запись: %1").arg(entry.title));
}

// Удаляет выбранную запись после подтверждения.
void MainWindow::deleteEntry() {
    const auto entry = m_model->entryAt(m_table->currentIndex().row());
    if (entry.id < 0)
        return;
    if (QMessageBox::question(this, tr("Удаление"),
                              tr("Удалить запись «%1»?").arg(entry.title))
        != QMessageBox::Yes)
        return;
    if (!m_repository->remove(entry.id))
        showError(m_repository->lastError());
    else {
        m_model->removeAt(m_table->currentIndex().row());
        updateDashboard();
        LogService::info(tr("Удалена запись: %1").arg(entry.title));
    }
}

// Экспортирует записи в JSON/XML.
void MainWindow::exportData() {
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Экспорт"), {}, tr("JSON (*.json);;XML (*.xml)"));
    if (path.isEmpty())
        return;
    QString error;
    const bool ok = path.endsWith(QStringLiteral(".xml"), Qt::CaseInsensitive)
                        ? ImportExportService::exportXml(path, m_model->entries(), m_crypto, error)
                        : ImportExportService::exportJson(path, m_model->entries(), m_crypto, error);
    if (!ok)
        showError(error);
    else {
        statusBar()->showMessage(tr("Экспорт завершён"), 3000);
        LogService::info(tr("Экспорт в %1").arg(path));
    }
}

// Импортирует записи из JSON/XML.
void MainWindow::importData() {
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Импорт"), {}, tr("JSON (*.json);;XML (*.xml)"));
    if (path.isEmpty())
        return;
    QVector<PasswordEntry> entries;
    QString error;
    const bool ok = path.endsWith(QStringLiteral(".xml"), Qt::CaseInsensitive)
                        ? ImportExportService::importXml(path, entries, m_crypto, error)
                        : ImportExportService::importJson(path, entries, m_crypto, error);
    if (!ok) {
        showError(error);
        return;
    }
    int imported = 0;
    for (auto entry : entries) {
        entry.id = -1;
        entry.password = QString::fromLatin1(m_crypto.encrypt(entry.password.toUtf8()));
        if (!m_repository->insert(entry))
            showError(m_repository->lastError());
        else {
            entry.password = QString::fromUtf8(m_crypto.decrypt(entry.password.toLatin1()));
            m_model->upsert(entry);
            ++imported;
        }
    }
    updateDashboard();
    statusBar()->showMessage(tr("Импортировано записей: %1").arg(imported), 3000);
    LogService::info(tr("Импорт из %1: записей %2, пропущено %3")
                         .arg(path).arg(imported).arg(entries.size() - imported));
}

// Выполняет HTTP GET и выводит результат.
void MainWindow::performHttpRequest() {
    m_settings.setValue(HTTP_URL_KEY, m_httpUrl->text());
    m_network->fetchJson(QUrl(m_httpUrl->text()));
    LogService::info(tr("HTTP-запрос: %1").arg(m_httpUrl->text()));
}

// Отправляет UDP-датаграмму.
void MainWindow::sendUdpPacket() {
    quint16 port = 0;
    if (!readPort(m_udpPort, port, QStringLiteral("UDP")))
        return;
    m_settings.setValue(UDP_ADDRESS_KEY, m_udpAddress->text());
    m_settings.setValue(UDP_PORT_KEY, m_udpPort->text());
    m_network->sendUdp(QHostAddress(m_udpAddress->text()), port,
                       m_udpPayload->text().toUtf8());
    LogService::info(tr("UDP-пакет отправлен на %1:%2").arg(m_udpAddress->text()).arg(port));
}

// Отправляет TCP-сообщение.
void MainWindow::sendTcpPacket() {
    quint16 port = 0;
    if (!readPort(m_tcpPort, port, QStringLiteral("TCP")))
        return;
    m_network->sendTcp(QHostAddress(m_tcpAddress->text()), port,
                       m_tcpPayload->text().toUtf8());
    LogService::info(tr("TCP-подключение к %1:%2").arg(m_tcpAddress->text()).arg(port));
}

// Запускает или останавливает локальный TCP-эхо-сервер.
void MainWindow::toggleTcpEchoServer() {
    quint16 port = 0;
    if (!readPort(m_tcpPort, port, QStringLiteral("TCP")))
        return;

    const QHostAddress address = QHostAddress(m_tcpAddress->text());
    if (m_network->isTcpEchoServerRunning()) {
        m_network->stopTcpEchoServer();
        m_tcpServerButton->setText(tr("Запустить эхо-сервер"));
        LogService::info(tr("TCP-эхо-сервер остановлен"));
        return;
    }

    if (m_network->startTcpEchoServer(address, port)) {
        m_tcpServerButton->setText(tr("Остановить эхо-сервер"));
        LogService::info(tr("TCP-эхо-сервер запущен на %1:%2")
                             .arg(address.toString()).arg(port));
    }
}

// Сохраняет настройки приложения.
void MainWindow::saveSettings() {
    m_settings.setValue(THEME_KEY, m_themeColor->text());
    m_settings.sync();
    LogService::info(tr("Настройки сохранены"));
    QMessageBox::information(this, tr("Настройки"),
                             tr("Настройки сохранены. Перезапустите приложение для применения темы."));
}

// Сохраняет все данные и настройки.
void MainWindow::saveAll() {
    m_settings.sync();
    statusBar()->showMessage(tr("Изменения сохранены"), 2000);
    LogService::info(tr("Автосохранение: настройки синхронизированы"));
}

// Периодическое автосохранение настроек.
void MainWindow::autosave() {
    m_settings.sync();
    LogService::info(tr("Автосохранение: %1 записей в хранилище")
                         .arg(m_model->entries().size()));
}

// Проверяет устаревшие пароли и показывает уведомления.
void MainWindow::checkReminders() {
    const ReminderService service;
    const auto reminders = service.findStale(m_model->entries());
    if (reminders.isEmpty())
        return;

    const int oldest = std::max_element(reminders.cbegin(), reminders.cend(),
                                        [](const auto &lhs, const auto &rhs) {
                                            return lhs.daysOld < rhs.daysOld;
                                        })
                           ->daysOld;
    const QString message =
        tr("Паролей старше %1 дней: %2 (самый старый — %3 дней).")
            .arg(ReminderService::DEFAULT_MAX_AGE_DAYS)
            .arg(reminders.size())
            .arg(oldest);

    if (m_tray)
        m_tray->showMessage(tr("Vault — напоминание"), message,
                            QSystemTrayIcon::Information);
    statusBar()->showMessage(message, 8000);
    LogService::info(message);
}

// Передаёт фокус полю поиска.
void MainWindow::focusSearch() {
    m_stack->setCurrentIndex(1);
    m_search->setFocus();
    m_search->selectAll();
}

// Показывает окно «О приложении».
void MainWindow::showAbout() {
    QMessageBox::about(this, tr("О программе"),
                       tr("Vault — менеджер паролей на Qt 6.\n"
                          "Локальное шифрование, SQLite, JSON/XML и сетевые инструменты."));
}

// Разбирает номер порта и показывает ошибку при некорректном вводе.
bool MainWindow::readPort(QLineEdit *field, quint16 &port, const QString &protocol) {
    bool ok = false;
    port = field->text().toUShort(&ok);
    if (!ok)
        showError(tr("Некорректный %1-порт").arg(protocol));
    return ok;
}

// Показывает сообщение об ошибке.
void MainWindow::showError(const QString &message) {
    QMessageBox::critical(this, tr("Ошибка"), message);
    statusBar()->showMessage(message, 5000);
    LogService::error(message);
}
