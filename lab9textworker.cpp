#include "lab9textworker.h"

#include <QDebug>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QMutexLocker>
#include <QRegularExpression>
#include <QThread>

#include <algorithm>

Lab9TextWorker::Lab9TextWorker(QObject *parent)
    : QObject(parent)
{
    qDebug() << "[LAB9-WORKER] worker created in" << QThread::currentThread();
}

void Lab9TextWorker::cancel()
{
    QMutexLocker locker(&m_mutex);
    m_cancelRequested = true;
    qDebug() << "[LAB9-WORKER] cancel requested from"
             << QThread::currentThread();
}

QList<QPair<QString, int>> Lab9TextWorker::snapshot(int limit) const
{
    QList<QPair<QString, int>> result;
    {
        QMutexLocker locker(&m_mutex);
        result.reserve(m_wordCounts.size());
        for (auto it = m_wordCounts.cbegin(); it != m_wordCounts.cend(); ++it)
            result.append(qMakePair(it.key(), it.value()));
    }

    std::sort(result.begin(), result.end(),
              [](const auto &a, const auto &b) {
                  return a.second > b.second;
              });
    if (result.size() > limit)
        result.resize(limit);
    return result;
}

void Lab9TextWorker::parseFile(const QString &path)
{
    qDebug() << "[LAB9-WORKER] parseFile in"
             << QThread::currentThread() << "|" << path;

    {
        QMutexLocker locker(&m_mutex);
        m_wordCounts.clear();
        m_cancelRequested = false;
    }

    const QFileInfo info(path);
    if (!info.exists()) {
        emit parsingError(QStringLiteral("Файл не найден: %1").arg(path));
        return;
    }
    if (!info.isFile()) {
        emit parsingError(QStringLiteral("Путь не является файлом: %1").arg(path));
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        emit parsingError(QStringLiteral("Не удалось открыть файл: %1")
                              .arg(file.errorString()));
        return;
    }

    const qint64 totalBytes = file.size();
    if (totalBytes <= 0) {
        emit parsingError(QStringLiteral("Файл пуст."));
        return;
    }

    QElapsedTimer timer;
    timer.start();
    static const QRegularExpression wordRegex(QStringLiteral("[\\p{L}\\p{N}]+"));
    QHash<QString, int> localCounts;
    qint64 readBytes = 0;
    int totalWords = 0;
    int lineNumber = 0;
    int lastPercent = -1;

    while (!file.atEnd()) {
        const QByteArray line = file.readLine();
        if (line.isEmpty())
            break;

        readBytes += line.size();
        const QString text = QString::fromUtf8(line).toLower();
        auto match = wordRegex.globalMatch(text);
        while (match.hasNext()) {
            ++localCounts[match.next().captured(0)];
            ++totalWords;
        }

        bool stopRequested = false;
        if (++lineNumber % 512 == 0) {
            QMutexLocker locker(&m_mutex);
            for (auto it = localCounts.cbegin(); it != localCounts.cend(); ++it)
                m_wordCounts[it.key()] += it.value();
            localCounts.clear();
            stopRequested = m_cancelRequested;
        }

        if (stopRequested) {
            qDebug() << "[LAB9-WORKER] parsing cancelled";
            emit parsingCancelled();
            return;
        }

        const int percent =
            static_cast<int>(readBytes * 100 / totalBytes);
        if (percent != lastPercent) {
            lastPercent = percent;
            emit progressChanged(percent);
        }
    }

    int uniqueWords = 0;
    {
        QMutexLocker locker(&m_mutex);
        for (auto it = localCounts.cbegin(); it != localCounts.cend(); ++it)
            m_wordCounts[it.key()] += it.value();
        uniqueWords = m_wordCounts.size();
    }

    qDebug() << "[LAB9-WORKER] complete:" << totalWords
             << "words," << uniqueWords << "unique,"
             << timer.elapsed() << "ms";
    emit progressChanged(100);
    emit parsingFinished(totalWords, uniqueWords, timer.elapsed());
}
