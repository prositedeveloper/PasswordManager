#pragma once

#include <QObject>
#include <QRunnable>
#include <QString>

/**
 * @file PasswordGeneratorWorker.h
 * @brief Фоновая задача генерации случайного пароля.
 *
 * Назначение:
 *   Выполняет генерацию пароля в отдельном потоке (через QThreadPool),
 *   чтобы не блокировать UI-поток при больших значениях длины или
 *   использовании криптостойкого источника случайности. Результат
 *   доставляется в поток-владелец через сигнал finished().
 *
 * Использование:
 *   auto *worker = new PasswordGeneratorWorker(length, useSymbols);
 *   connect(worker, &PasswordGeneratorWorker::finished,
 *           this,   &SomeReceiver::onPasswordReady);
 *   QThreadPool::globalInstance()->start(worker);
 *
 *   ВАЖНО: после start() объект переходит во владение QThreadPool
 *   и будет удалён автоматически (QThreadPool::start() удаляет
 *   QRunnable при завершении, если не выставлен autoDelete = false).
 *   Не удаляйте worker вручную после запуска.
 *
 * Потокобезопасность:
 *   QObject-часть (сигналы/слоты) должна создаваться в потоке-владельце;
 *   run() выполняется в рабочем потоке пула. Сигнал finished() доставляется
 *   в поток получателя через queued-соединение автоматически.
 */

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
