#pragma once

#include <QString>
#include <QDateTime>

struct PasswordEntry {
    int id = -1;
    QString title;
    QString username;
    QString password;
    QString url;
    QString notes;
    QString category;
    QDateTime createdAt;
    QDateTime updatedAt;

    bool isValid() const {
        return !title.trimmed().isEmpty() && !password.isEmpty();
    }
};
