#pragma once

#include <QObject>
#include <QRunnable>
#include <QString>

class PasswordGeneratorWorker : public QObject, public QRunnable {
    Q_OBJECT

public:
    PasswordGeneratorWorker(int length, bool useSymbols);

    void run() override;

signals:
    void finished(const QString &password);

private:
    int m_length;
    bool m_useSymbols;
};
