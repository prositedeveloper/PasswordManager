#include "LogService.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QMutex>
#include <QMutexLocker>
#include <QStandardPaths>

namespace {
constexpr qint64 MAX_LOG_BYTES = 1024 * 1024; // 1 MiB, затем ротация в vault.log.1
QMutex g_logMutex;
bool g_handlerInstalled = false;

void ensureDirectory() {
    QDir().mkpath(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
}
} // namespace

QString LogService::logPath() {
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
        .filePath(QStringLiteral("vault.log"));
}

void LogService::initialize() {
    QMutexLocker locker(&g_logMutex);
    ensureDirectory();
    if (!g_handlerInstalled) {
        qInstallMessageHandler(&LogService::messageHandler);
        g_handlerInstalled = true;
    }
}

void LogService::write(const QString &level, const QString &message) {
    QMutexLocker locker(&g_logMutex);
    ensureDirectory();

    const QString path = logPath();
    QFile file(path);
    if (file.exists() && file.size() > MAX_LOG_BYTES) {
        const QString backup = path + QStringLiteral(".1");
        QFile::remove(backup);
        QFile::rename(path, backup);
    }
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        return;

    const QString line = QStringLiteral("%1 [%2] %3\n")
                             .arg(QDateTime::currentDateTime().toString(Qt::ISODate),
                                  level, message);
    file.write(line.toUtf8());
}

void LogService::info(const QString &message) {
    write(QStringLiteral("INFO"), message);
}

void LogService::warning(const QString &message) {
    write(QStringLiteral("WARN"), message);
}

void LogService::error(const QString &message) {
    write(QStringLiteral("ERROR"), message);
}

void LogService::messageHandler(QtMsgType type, const QMessageLogContext &,
                                const QString &message) {
    switch (type) {
    case QtDebugMsg:
        write(QStringLiteral("DEBUG"), message);
        break;
    case QtInfoMsg:
        write(QStringLiteral("INFO"), message);
        break;
    case QtWarningMsg:
        write(QStringLiteral("WARN"), message);
        break;
    case QtCriticalMsg:
    case QtFatalMsg:
        write(QStringLiteral("ERROR"), message);
        break;
    }
}
