#pragma once

#include <QHostAddress>
#include <QNetworkAccessManager>
#include <QObject>
#include <QTcpServer>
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
 * TCP:
 *   Каждая отправка создаёт собственный QTcpSocket. Повторные нажатия не
 *   конфликтуют друг с другом, а сокет удаляется после завершения.
 *   Дополнительно доступен локальный эхо-сервер для проверки отправки
 *   без внешних утилит.
 *
 * Асинхронность:
 *   Все методы не блокируют вызывающий поток. Результат сообщается
 *   через сигналы httpFinished/httpFailed, udpSent/udpFailed и
 *   tcpSent/tcpFailed.
 */
class NetworkService : public QObject {
    Q_OBJECT

public:
    explicit NetworkService(QObject *parent = nullptr);

    void fetchJson(const QUrl &url);
    void sendUdp(const QHostAddress &address, quint16 port, const QByteArray &payload);
    void sendTcp(const QHostAddress &address, quint16 port, const QByteArray &payload);

    /** Запускает локальный TCP-эхо-сервер; возвращает false при ошибке. */
    bool startTcpEchoServer(const QHostAddress &address, quint16 port);
    void stopTcpEchoServer();
    bool isTcpEchoServerRunning() const;

signals:
    void httpFinished(const QByteArray &data);
    void httpFailed(const QString &message);
    void udpSent(const QString &message);
    void udpFailed(const QString &message);
    void tcpSent(const QString &message);
    void tcpFailed(const QString &message);
    void tcpServerStateChanged(const QString &message);
    void tcpMessageReceived(const QString &message);

private:
    QNetworkAccessManager m_http;
    QUdpSocket m_udp;
    QTcpServer m_tcpServer;
};
