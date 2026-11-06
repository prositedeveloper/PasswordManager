#pragma once

#include "PasswordEntry.h"
#include "CryptoService.h"

#include <QVector>

class ImportExportService {
public:
    static bool exportJson(const QString &path, const QVector<PasswordEntry> &entries,
                           const CryptoService &crypto, QString &error);
    static bool importJson(const QString &path, QVector<PasswordEntry> &entries,
                           const CryptoService &crypto, QString &error);
    static bool exportXml(const QString &path, const QVector<PasswordEntry> &entries,
                          const CryptoService &crypto, QString &error);
    static bool importXml(const QString &path, QVector<PasswordEntry> &entries,
                          const CryptoService &crypto, QString &error);
};
