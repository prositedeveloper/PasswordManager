#pragma once

#include <QHostAddress>
#include <QNetworkAccessManager>
#include <QObject>
#include <QTcpSocket>
#include <QUdpSocket>

/**
 * @file NetworkService.h
 * @brief Сетевой сервис для асинхронных HTTP-, UDP- и TCP-операций.
 *
 * Назначение:
 *   Инкапсулирует работу с сетью, чтобы UI-код не зависел от деталей
 *   Qt Network. Предоставляет три независимых канала:
 *     - HTTP GET через QNetworkAccessManager;
 *     - UDP через QUdpSocket (отправка датаграмм);
 *     - TCP через QTcpSocket (отправка сообщения по установленному соединению).
 *
 * Асинхронность:
 *   Все методы не блокируют вызывающий поток. Результат сообщается
 *   через сигналы httpFinished/httpFailed, udpSent/udpFailed и
 *   tcpSent/tcpFailed.
 *
 * Потокобезопасность:
 *   Экземпляр должен создаваться и использоваться в одном потоке
 *   (обычно в UI-потоке).
 */

class NetworkService : public QObject {
    Q_OBJECT

public:
    explicit NetworkService(QObject *parent = nullptr);

    void fetchJson(const QUrl &url);
    void sendUdp(const QHostAddress &address, quint16 port, const QByteArray &payload);
    void sendTcp(const QHostAddress &address, quint16 port, const QByteArray &payload);

signals:
    void httpFinished(const QByteArray &data);
    void httpFailed(const QString &message);
    void udpSent(const QString &message);
    void udpFailed(const QString &message);
    void tcpSent(const QString &message);
    void tcpFailed(const QString &message);

private:
    QNetworkAccessManager m_http;
    QUdpSocket m_udp;
    QTcpSocket m_tcp;
};
