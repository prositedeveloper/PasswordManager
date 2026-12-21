#include "PasswordEntryDialog.h"

#include "PasswordGenerator.h"
#include "PasswordStrengthWidget.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QThreadPool>
#include <QUrl>
#include <QVBoxLayout>

PasswordEntryDialog::PasswordEntryDialog(QWidget *parent)
    : QDialog(parent) {
    setWindowTitle(tr("Запись пароля"));
    resize(560, 620);

    m_title = new QLineEdit;
    m_username = new QLineEdit;
    m_password = new QLineEdit;
    m_password->setEchoMode(QLineEdit::Password);
    m_url = new QLineEdit;
    m_category = new QLineEdit;
    m_category->setPlaceholderText(tr("Например: Работа"));
    m_status = new QComboBox;
    m_status->addItems(PasswordEntry::statuses());
    m_notes = new QPlainTextEdit;
    m_length = new QSpinBox;
    m_length->setRange(8, 64);
    m_length->setValue(20);
    m_strength = new PasswordStrengthWidget;

    auto *showPassword = new QCheckBox(tr("Показать пароль"));
    connect(showPassword, &QCheckBox::toggled, this, [this](bool checked) {
        m_password->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
    });

    auto *generateButton = new QPushButton(tr("Сгенерировать"));
    auto *symbols = new QCheckBox(tr("Спецсимволы"));
    symbols->setChecked(true);
    connect(generateButton, &QPushButton::clicked, this, [this, symbols] {
        auto *worker = new PasswordGeneratorWorker(m_length->value(), symbols->isChecked());
        connect(worker, &PasswordGeneratorWorker::finished, this, [this](const QString &value) {
            m_password->setText(value);
            updateStrength();
        });
        QThreadPool::globalInstance()->start(worker);
    });

    auto *form = new QFormLayout;
    form->addRow(tr("Название *"), m_title);
    form->addRow(tr("Логин"), m_username);
    form->addRow(tr("Пароль *"), m_password);
    form->addRow(QString(), showPassword);
    form->addRow(tr("Сайт"), m_url);
    form->addRow(tr("Категория"), m_category);
    form->addRow(tr("Статус"), m_status);
    form->addRow(tr("Заметки"), m_notes);

    auto *generatorLayout = new QHBoxLayout;
    generatorLayout->addWidget(new QLabel(tr("Длина")));
    generatorLayout->addWidget(m_length);
    generatorLayout->addWidget(symbols);
    generatorLayout->addStretch();
    generatorLayout->addWidget(generateButton);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, [this] {
        const auto value = entry();
        if (!value.isValid()) {
            QMessageBox::warning(this, tr("Проверка"),
                                 tr("Укажите название и пароль."));
            return;
        }
        if (!value.url.isEmpty() && !QUrl(value.url).isValid()) {
            QMessageBox::warning(this, tr("Проверка"),
                                 tr("Некорректный адрес сайта."));
            return;
        }
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addLayout(generatorLayout);
    layout->addWidget(m_strength);
    layout->addWidget(buttons);

    connect(m_password, &QLineEdit::textChanged, this, &PasswordEntryDialog::updateStrength);
    updateStrength();
}

// Заполняет форму значениями существующей записи.
void PasswordEntryDialog::setEntry(const PasswordEntry &entry) {
    m_id = entry.id;
    m_createdAt = entry.createdAt;
    m_title->setText(entry.title);
    m_username->setText(entry.username);
    m_password->setText(entry.password);
    m_url->setText(entry.url);
    m_category->setText(entry.category);
    m_status->setCurrentText(entry.status);
    m_notes->setPlainText(entry.notes);
    updateStrength();
}

// Собирает PasswordEntry из значений полей формы.
PasswordEntry PasswordEntryDialog::entry() const {
    PasswordEntry entry;
    entry.id = m_id;
    entry.title = m_title->text().trimmed();
    entry.username = m_username->text().trimmed();
    entry.password = m_password->text();
    entry.url = m_url->text().trimmed();
    entry.category = m_category->text().trimmed();
    entry.status = m_status->currentText();
    entry.notes = m_notes->toPlainText().trimmed();
    const auto now = QDateTime::currentDateTimeUtc();
    entry.createdAt = m_id < 0 ? now : m_createdAt;
    entry.updatedAt = now;
    return entry;
}

// Обновляет индикатор стойкости пароля.
void PasswordEntryDialog::updateStrength() {
    m_strength->animateToScore(PasswordStrengthWidget::calculate(m_password->text()));
}
