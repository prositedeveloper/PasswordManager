#include "ReminderService.h"

#include <QDateTime>

namespace {
constexpr qint64 SECONDS_PER_DAY = 24 * 60 * 60;
} // namespace

ReminderService::ReminderService(int maxAgeDays)
    : m_maxAgeDays(maxAgeDays) {
}

// Находит записи с устаревшими паролями.
QVector<ReminderService::Reminder> ReminderService::findStale(
    const QVector<PasswordEntry> &entries) const {
    QVector<Reminder> result;
    const QDateTime now = QDateTime::currentDateTimeUtc();
    const QDateTime threshold = now.addDays(-m_maxAgeDays);

    for (const auto &entry : entries) {
        if (!entry.updatedAt.isValid() || entry.updatedAt >= threshold)
            continue;
        const auto daysOld = static_cast<int>(entry.updatedAt.secsTo(now) / SECONDS_PER_DAY);
        result.append(Reminder{entry.id, entry.title, daysOld});
    }
    return result;
}
