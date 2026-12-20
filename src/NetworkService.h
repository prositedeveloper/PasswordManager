#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QUdpSocket>

/**
 * @file NetworkService.h
 * @brief Сетевой сервис для асинхронных HTTP- и UDP-операций.
 *
 * Назначение:
 *   Инкапсулирует работу с сетью, чтобы UI-код не зависел от деталей
 *   Qt Network. Предоставляет два независимых канала:
 *     - HTTP GET через QNetworkAccessManager (получение JSON/данных по URL);
 *     - UDP через QUdpSocket (отправка датаграмм на заданный адрес и порт).
 *
 * Асинхронность:
 *   Оба метода не блокируют вызывающий поток. Результат сообщается
 *   через сигналы:
 *     - fetchJson()  -> httpFinished(data)  либо httpFailed(message);
 *     - sendUdp()    -> udpSent(message)    либо udpFailed(message).
 *   Это позволяет подключать сигналы к слотам MainWindow без риска
 *   подвесить интерфейс.
 *
 * Потокобезопасность:
 *   Экземпляр должен создаваться и использоваться в одном потоке
 *   (обычно в UI-потоке); QNetworkAccessManager и QUdpSocket
 *   привязаны к потоку-владельцу.
 *
 * Пример использования:
 *   auto *net = new NetworkService(this);
 *   connect(net, &NetworkService::httpFinished, this, &MainWindow::onHttpData);
 *   connect(net, &NetworkService::httpFailed,   this, &MainWindow::onHttpError);
 *   net->fetchJson(QUrl("https://example.com/data.json"));
 */

class NetworkService : public QObject {
    Q_OBJECT

public:
    explicit NetworkService(QObject *parent = nullptr);

    void fetchJson(const QUrl &url);
    void sendUdp(const QHostAddress &address, quint16 port, const QByteArray &payload);

signals:
    void httpFinished(const QByteArray &data);
    void httpFailed(const QString &message);
    void udpSent(const QString &message);
    void udpFailed(const QString &message);

private:
    QNetworkAccessManager m_http;
    QUdpSocket m_udp;
};
