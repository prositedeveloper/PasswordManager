#pragma once

#include <QObject>
#include <QString>

/**
 * @file LogService.h
 * @brief Сервис файлового логирования приложения.
 *
 * Назначение:
 *   Централизованно пишет диагностические сообщения в файл vault.log
 *   в каталоге AppDataLocation. Устанавливает обработчик
 *   qInstallMessageHandler(), поэтому все qDebug/qWarning/qCritical
 *   проекта попадают в один лог.
 *
 * Использование:
 *   LogService::initialize();              // один раз в main()
 *   LogService::info("Приложение запущено"); // ключевые действия
 *
 * Потокобезопасность:
 *   Запись защищена мьютексом, сервис можно вызывать из рабочих потоков.
 */
class LogService : public QObject {
    Q_OBJECT

public:
    /** Устанавливает обработчик сообщений и создаёт каталог лога. */
    static void initialize();

    static void info(const QString &message);
    static void warning(const QString &message);
    static void error(const QString &message);

    /** Возвращает полный путь к файлу лога. */
    static QString logPath();

private:
    static void write(const QString &level, const QString &message);
    static void messageHandler(QtMsgType type, const QMessageLogContext &context,
                               const QString &message);
};
