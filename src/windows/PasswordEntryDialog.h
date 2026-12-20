#pragma once

#include "PasswordEntry.h"

#include <QComboBox>
#include <QDialog>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QSpinBox>

class PasswordStrengthWidget;

/**
 * @file PasswordEntryDialog.h
 * @brief Диалог создания/редактирования одной записи PasswordEntry.
 *
 * Назначение:
 *   Модальный диалог, через который пользователь вводит или изменяет
 *   данные учётной записи: название, логин, пароль, URL, категорию
 *   и заметки. Диалог также умеет генерировать пароль и визуально
 *   оценивать его стойкость.
 *
 * Сценарии использования:
 *   - Создание новой записи:
 *       PasswordEntryDialog dlg(parent);
 *       if (dlg.exec() == QDialog::Accepted) {
 *           PasswordEntry e = dlg.entry();
 *           // e.id == -1, e.createdAt/updatedAt будут проставлены позже
 *       }
 *
 *   - Редактирование существующей записи:
 *       PasswordEntryDialog dlg(parent);
 *       dlg.setEntry(existing);
 *       if (dlg.exec() == QDialog::Accepted) {
 *           PasswordEntry updated = dlg.entry(); // id/createdAt сохранены
 *       }
 *
 * Поведение:
 *   - setEntry() заполняет поля значениями entry и запоминает id и
 *     createdAt, чтобы entry() вернул их без изменений.
 *   - entry() собирает PasswordEntry из текущих значений виджетов
 *     (id и createdAt берутся из сохранённых, updatedAt = QDateTime::currentDateTime()).
 *   - generatePassword() заполняет поле пароля случайным паролем
 *     длины m_length.
 *   - updateStrength() пересчитывает индикатор стойкости
 *     (PasswordStrengthWidget) при изменении пароля.
 *
 * Примечание:
 *   Пароль в диалоге отображается в QLineEdit; при необходимости
 *   поле может использовать EchoMode::Password (настраивается в .cpp).
 */


class PasswordEntryDialog : public QDialog {
    Q_OBJECT

public:
    explicit PasswordEntryDialog(QWidget *parent = nullptr);

    void setEntry(const PasswordEntry &entry);
    PasswordEntry entry() const;

private slots:
    void generatePassword();
    void updateStrength();

private:
    QLineEdit *m_title;
    QLineEdit *m_username;
    QLineEdit *m_password;
    QLineEdit *m_url;
    QLineEdit *m_category;
    QComboBox *m_status;
    QPlainTextEdit *m_notes;
    QSpinBox *m_length;
    PasswordStrengthWidget *m_strength;
    int m_id = -1;
    QDateTime m_createdAt;
};
