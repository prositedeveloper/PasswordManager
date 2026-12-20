#pragma once

#include "PasswordEntry.h"

#include <QVector>

/**
 * @file ReminderService.h
 * @brief Сервис напоминаний об устаревших паролях.
 *
 * Назначение:
 *   Отделяет бизнес-правило «пароль пора обновить» от UI. Метод findStale()
 *   возвращает записи, чья дата обновления старше порога (по умолчанию —
 *   90 дней). MainWindow использует результат для уведомления в трее
 *   и в строке состояния.
 *
 * Потокобезопасность:
 *   Сервис не хранит состояние между вызовами, кроме порога m_maxAgeDays.
 */
class ReminderService {
public:
    /** Порог устаревания по умолчанию. */
    static constexpr int DEFAULT_MAX_AGE_DAYS = 90;

    struct Reminder {
        int entryId = -1;
        QString title;
        int daysOld = 0;
    };

    explicit ReminderService(int maxAgeDays = DEFAULT_MAX_AGE_DAYS);

    /** Возвращает записи, не обновлявшиеся дольше порога. */
    QVector<Reminder> findStale(const QVector<PasswordEntry> &entries) const;

private:
    int m_maxAgeDays;
};
