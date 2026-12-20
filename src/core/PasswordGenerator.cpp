#include "PasswordGenerator.h"

#include <QRandomGenerator>

PasswordGeneratorWorker::PasswordGeneratorWorker(int length, bool useSymbols)
    : m_length(length), m_useSymbols(useSymbols) {
    setAutoDelete(true);
}

void PasswordGeneratorWorker::run() {
    const QString characters =
        "ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz23456789"
        + QString(m_useSymbols ? "!@#$%^&*()-_=+?" : "");
    QString password;
    password.reserve(m_length);
    for (int i = 0; i < m_length; ++i) {
        const quint32 index = QRandomGenerator::global()->bounded(
            static_cast<quint32>(characters.size()));
        password.append(characters.at(static_cast<qsizetype>(index)));
    }
    emit finished(password);
}
