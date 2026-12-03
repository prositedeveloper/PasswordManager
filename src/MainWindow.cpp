#include "MainWindow.h"

#include "ImportExportService.h"
#include "PasswordEntryDialog.h"
#include "PasswordStrengthWidget.h"

#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSet>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <array>

namespace {
constexpr auto kSaltKey = "security/salt";
constexpr auto kVerificationKey = "security/verification";
constexpr auto kThemeKey = "appearance/accent";
constexpr auto kHttpKey = "network/httpUrl";
constexpr auto kUdpAddressKey = "network/udpAddress";
constexpr auto kUdpPortKey = "network/udpPort";

QPushButton *navButton(const QString &text) {
    auto *button = new QPushButton(text);
    button->setCheckable(true);
    button->setMinimumHeight(46);
    button->setObjectName("navButton");
    return button;
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_model(new PasswordModel(this)) {
    setWindowTitle(tr("Vault — Менеджер паролей"));
    resize(1180, 760);
    setupUi();

    if (!unlock()) {
        QTimer::singleShot(0, this, &QWidget::close);
        return;
    }

    const QString dataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataPath);
    m_repository = std::make_unique<PasswordRepository>(
        QDir(dataPath).filePath("passwords.sqlite"));
    if (!m_repository->open()) {
        showError(tr("Не удалось открыть базу данных: %1").arg(m_repository->lastError()));
        return;
    }
    reloadEntries();
}

void MainWindow::setupUi() {
    auto *central = new QWidget;
    auto *mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    auto *sidebar = new QWidget;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(220);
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
    statusBar()->showMessage(tr("Готово"));

    const QString accent = m_settings.value(kThemeKey, "#22d3ee").toString();
    setStyleSheet(QString(R"(
        QMainWindow, QDialog { background: #0b1220; color: #dbe7f4; }
        QWidget { color: #dbe7f4; font-family: "Arial", "Segoe UI", "Noto Sans", "DejaVu Sans", sans-serif; font-size: 10pt; }
        #sidebar { background: #101a2a; border-right: 1px solid #223047; }
        #brand { color: %1; font-size: 24pt; font-weight: 800; letter-spacing: 4px; }
        #subtitle, #footer { color: #71849d; font-size: 9pt; }
        #navButton { text-align:left; padding-left:14px; border:none; border-radius:8px;
                     background: transparent; color:#93a4ba; }
        #navButton:hover { background:#17253a; color:white; }
        #navButton:checked { background:%1; color:#07111f; font-weight:700; }
        QLineEdit, QPlainTextEdit, QSpinBox, QComboBox {
            background:#111d2e; border:1px solid #293b55; border-radius:8px;
            padding:8px; selection-background-color:%1;
        }
        QPushButton { background:%1; color:#07111f; border:none; border-radius:8px;
                      padding:9px 16px; font-weight:700; }
        QPushButton:hover { background:#67e8f9; }
        QPushButton#secondary { background:#1c2a40; color:#dbe7f4; }
        QTableView { background:#101a2a; alternate-background-color:#132039;
                     gridline-color:#223047; border:1px solid #223047; border-radius:10px; }
        QHeaderView::section { background:#17253a; color:#9fb1c7; border:none;
                               padding:8px; }
        QTableView::item { padding:8px; }
        QTableView::item:selected { background:%1; color:#07111f; }
        QLabel#pageTitle { font-size:22pt; font-weight:800; }
        QLabel#pageSubtitle { color:#71849d; }
        QGroupBox { border:1px solid #26364f; border-radius:10px; margin-top:12px;
                    padding:14px; font-weight:700; }
        QGroupBox::title { subcontrol-origin: margin; left:12px; padding:0 6px; }
    )").arg(accent));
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
    strength->animateToScore(85);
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

    auto *toolbar = new QHBoxLayout;
    m_search = new QLineEdit;
    m_search->setPlaceholderText(tr("Поиск по названию, логину, сайту..."));
    auto *addButton = new QPushButton(tr("+ Добавить"));
    auto *editButton = new QPushButton(tr("Изменить"));
    editButton->setObjectName("secondary");
    auto *deleteButton = new QPushButton(tr("Удалить"));
    deleteButton->setObjectName("secondary");
    auto *copyButton = new QPushButton(tr("Копировать пароль"));
    copyButton->setObjectName("secondary");
    toolbar->addWidget(m_search, 1);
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
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setColumnHidden(PasswordModel::Password, false);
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
    connect(addButton, &QPushButton::clicked, this, &MainWindow::addEntry);
    connect(editButton, &QPushButton::clicked, this, &MainWindow::editEntry);
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::deleteEntry);
    connect(copyButton, &QPushButton::clicked, this, [this] {
        const auto entry = m_model->entryAt(m_table->currentIndex().row());
        if (!entry.password.isEmpty()) {
            QApplication::clipboard()->setText(entry.password);
            statusBar()->showMessage(tr("Пароль скопирован в буфер"), 3000);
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
    m_httpUrl = new QLineEdit(m_settings.value(kHttpKey,
        "https://jsonplaceholder.typicode.com/todos/1").toString());
    auto *httpButton = new QPushButton(tr("Получить JSON"));
    httpLayout->addWidget(m_httpUrl, 1);
    httpLayout->addWidget(httpButton);

    auto *udpBox = new QGroupBox(tr("UDP-пакет"));
    auto *udpLayout = new QHBoxLayout(udpBox);
    m_udpAddress = new QLineEdit(m_settings.value(kUdpAddressKey, "127.0.0.1").toString());
    m_udpPort = new QLineEdit(m_settings.value(kUdpPortKey, "5555").toString());
    m_udpPayload = new QLineEdit(tr("Vault ping"));
    auto *udpButton = new QPushButton(tr("Отправить"));
    udpLayout->addWidget(m_udpAddress);
    udpLayout->addWidget(m_udpPort);
    udpLayout->addWidget(m_udpPayload, 1);
    udpLayout->addWidget(udpButton);

    auto *output = new QPlainTextEdit;
    output->setReadOnly(true);
    output->setPlaceholderText(tr("Ответы HTTP и UDP появятся здесь..."));

    layout->addWidget(httpBox);
    layout->addWidget(udpBox);
    layout->addWidget(output, 1);

    m_network = new NetworkService(this);
    connect(httpButton, &QPushButton::clicked, this, &MainWindow::performHttpRequest);
    connect(udpButton, &QPushButton::clicked, this, &MainWindow::sendUdpPacket);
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
    m_themeColor = new QLineEdit(m_settings.value(kThemeKey, "#22d3ee").toString());
    formLayout->addRow(tr("Акцентный цвет"), m_themeColor);
    layout->addWidget(form);

    auto *security = new QGroupBox(tr("Безопасность"));
    auto *securityLayout = new QVBoxLayout(security);
    securityLayout->addWidget(new QLabel(tr("Мастер-пароль используется для шифрования всех записей.")));
    securityLayout->addWidget(new QLabel(tr("База данных: AppDataLocation/passwords.sqlite")));
    layout->addWidget(security);
    layout->addStretch();

    auto *save = new QPushButton(tr("Сохранить настройки"));
    connect(save, &QPushButton::clicked, this, &MainWindow::saveSettings);
    layout->addWidget(save, 0, Qt::AlignRight);
    return page;
}

bool MainWindow::unlock() {
    QByteArray salt = QByteArray::fromBase64(m_settings.value(kSaltKey).toByteArray());
    QByteArray verification = QByteArray::fromBase64(
        m_settings.value(kVerificationKey).toByteArray());
    if (salt.isEmpty()) {
        salt = CryptoService::createSalt();
        bool ok = false;
        const QString password = QInputDialog::getText(
            this, tr("Первый запуск"), tr("Создайте мастер-пароль:"),
            QLineEdit::Password, {}, &ok);
        if (!ok || password.size() < 8) {
            QMessageBox::warning(this, tr("Мастер-пароль"),
                                 tr("Пароль должен содержать не менее 8 символов."));
            return false;
        }
        m_crypto.initialize(password, salt);
        verification = m_crypto.encrypt("Vault verification v1");
        m_settings.setValue(kSaltKey, salt.toBase64());
        m_settings.setValue(kVerificationKey, verification.toBase64());
        return true;
    }

    for (int attempt = 0; attempt < 3; ++attempt) {
        bool ok = false;
        const QString password = QInputDialog::getText(
            this, tr("Разблокировка"), tr("Введите мастер-пароль:"),
            QLineEdit::Password, {}, &ok);
        if (!ok)
            return false;
        m_crypto.initialize(password, salt);
        if (m_crypto.decrypt(verification) == "Vault verification v1")
            return true;
        QMessageBox::warning(this, tr("Ошибка"), tr("Неверный мастер-пароль."));
    }
    return false;
}

void MainWindow::reloadEntries() {
    QVector<PasswordEntry> entries;
    for (auto entry : m_repository->loadAll()) {
        entry.password = QString::fromUtf8(m_crypto.decrypt(entry.password.toLatin1()));
        if (entry.isValid())
            entries.append(entry);
    }
    m_model->setEntries(entries);
    updateDashboard();
}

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
}

void MainWindow::addEntry() {
    PasswordEntryDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted)
        persistEntry(dialog.entry());
}

void MainWindow::editEntry() {
    const auto entry = m_model->entryAt(m_table->currentIndex().row());
    if (entry.id < 0)
        return;
    PasswordEntryDialog dialog(this);
    dialog.setEntry(entry);
    if (dialog.exec() == QDialog::Accepted)
        persistEntry(dialog.entry());
}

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
}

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
    }
}

void MainWindow::exportData() {
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Экспорт"), {}, tr("JSON (*.json);;XML (*.xml)"));
    if (path.isEmpty())
        return;
    QString error;
    const bool ok = path.endsWith(".xml", Qt::CaseInsensitive)
                        ? ImportExportService::exportXml(path, m_model->entries(), m_crypto, error)
                        : ImportExportService::exportJson(path, m_model->entries(), m_crypto, error);
    if (!ok)
        showError(error);
    else
        statusBar()->showMessage(tr("Экспорт завершён"), 3000);
}

void MainWindow::importData() {
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Импорт"), {}, tr("JSON (*.json);;XML (*.xml)"));
    if (path.isEmpty())
        return;
    QVector<PasswordEntry> entries;
    QString error;
    const bool ok = path.endsWith(".xml", Qt::CaseInsensitive)
                        ? ImportExportService::importXml(path, entries, m_crypto, error)
                        : ImportExportService::importJson(path, entries, m_crypto, error);
    if (!ok) {
        showError(error);
        return;
    }
    for (auto entry : entries) {
        entry.id = -1;
        entry.password = QString::fromLatin1(m_crypto.encrypt(entry.password.toUtf8()));
        if (!m_repository->insert(entry))
            showError(m_repository->lastError());
        else {
            entry.password = QString::fromUtf8(m_crypto.decrypt(entry.password.toLatin1()));
            m_model->upsert(entry);
        }
    }
    updateDashboard();
    statusBar()->showMessage(tr("Импортировано записей: %1").arg(entries.size()), 3000);
}

void MainWindow::performHttpRequest() {
    m_settings.setValue(kHttpKey, m_httpUrl->text());
    m_network->fetchJson(QUrl(m_httpUrl->text()));
}

void MainWindow::sendUdpPacket() {
    bool ok = false;
    const quint16 port = m_udpPort->text().toUShort(&ok);
    if (!ok) {
        showError(tr("Некорректный UDP-порт"));
        return;
    }
    m_settings.setValue(kUdpAddressKey, m_udpAddress->text());
    m_settings.setValue(kUdpPortKey, m_udpPort->text());
    m_network->sendUdp(QHostAddress(m_udpAddress->text()), port,
                       m_udpPayload->text().toUtf8());
}

void MainWindow::saveSettings() {
    m_settings.setValue(kThemeKey, m_themeColor->text());
    m_settings.sync();
    QMessageBox::information(this, tr("Настройки"), tr("Настройки сохранены. Перезапустите приложение для применения темы."));
}

void MainWindow::showError(const QString &message) {
    QMessageBox::critical(this, tr("Ошибка"), message);
    statusBar()->showMessage(message, 5000);
}
