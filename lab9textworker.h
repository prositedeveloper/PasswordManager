#ifndef LAB9TEXTWORKER_H
#define LAB9TEXTWORKER_H

#include <QHash>
#include <QList>
#include <QMutex>
#include <QObject>
#include <QPair>
#include <QString>

class Lab9TextWorker : public QObject
{
    Q_OBJECT

public:
    explicit Lab9TextWorker(QObject *parent = nullptr);

    void cancel();
    QList<QPair<QString, int>> snapshot(int limit) const;

public slots:
    void parseFile(const QString &path);

signals:
    void progressChanged(int percent);
    void parsingFinished(int words, int uniqueWords, qint64 elapsedMs);
    void parsingError(const QString &message);
    void parsingCancelled();

private:
    mutable QMutex m_mutex;
    QHash<QString, int> m_wordCounts;
    bool m_cancelRequested = false;
};

#endif
