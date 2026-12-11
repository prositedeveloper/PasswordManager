#pragma once

#include "PasswordEntry.h"

#include <QDialog>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QSpinBox>

class PasswordStrengthWidget;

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
    QPlainTextEdit *m_notes;
    QSpinBox *m_length;
    PasswordStrengthWidget *m_strength;
    int m_id = -1;
    QDateTime m_createdAt;
};
