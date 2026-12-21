#include "NetworkService.h"

#include <QNetworkReply>
#include <QTimer>

#include <memory>

namespace {
// Таймаут TCP-подключения, чтобы сетевая операция не блокировала UI бесконечно.
constexpr int TCP_TIMEOUT_MS = 3000;
} // namespace

NetworkService::NetworkService(QObject *parent)
    : QObject(parent) {
    // Подключаем один раз: повторные старт/стоп не должны дублировать эхо.
    connect(&m_tcpServer, &QTcpServer::newConnection, this, [this] {
        while (m_tcpServer.hasPendingConnections()) {
            auto *client = m_tcpServer.nextPendingConnection();
            connect(client, &QTcpSocket::readyRead, client, [this, client] {
                const QByteArray data = client->readAll();
                client->write(data);
                client->flush();
                emit tcpMessageReceived(QString::fromUtf8(data));
            });
            connect(client, &QTcpSocket::disconnected, client,
                    &QObject::deleteLater);
        }
    });
}

// Асинхронно выполняет HTTP GET.
void NetworkService::fetchJson(const QUrl &url) {
    if (!url.isValid() || !url.scheme().startsWith("http")) {
        emit httpFailed(tr("Некорректный HTTP URL"));
        return;
    }
    auto *reply = m_http.get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        if (reply->error() != QNetworkReply::NoError)
            emit httpFailed(reply->errorString());
        else
            emit httpFinished(reply->readAll());
        reply->deleteLater();
    });
}

// Отправляет UDP-датаграмму.
void NetworkService::sendUdp(const QHostAddress &address, quint16 port,
                             const QByteArray &payload) {
    const qint64 sent = m_udp.writeDatagram(payload, address, port);
    if (sent < 0)
        emit udpFailed(m_udp.errorString());
    else
        emit udpSent(tr("UDP-пакет отправлен (%1 байт)").arg(sent));
}

// Отправляет TCP-сообщение через отдельный сокет.
void NetworkService::sendTcp(const QHostAddress &address, quint16 port,
                             const QByteArray &payload) {
    if (address.isNull() || port == 0) {
        emit tcpFailed(tr("Некорректный TCP-адрес или порт"));
        return;
    }

    // Новый сокет на каждую отправку: повторные нажатия не приводят к
    // «соединение уже активно», а state() старого сокета не влияет на новый.
    auto *socket = new QTcpSocket(this);
    auto finished = std::make_shared<bool>(false);

    connect(socket, &QTcpSocket::connected, this,
            [this, socket, payload, finished] {
                if (*finished)
                    return;
                *finished = true;
                socket->write(payload);
                socket->flush();
                emit tcpSent(tr("TCP-сообщение отправлено (%1 байт)")
                                 .arg(payload.size()));
                socket->disconnectFromHost();
            });

    connect(socket, &QTcpSocket::errorOccurred, this,
            [this, socket, finished](QAbstractSocket::SocketError) {
                if (*finished)
                    return;
                *finished = true;
                emit tcpFailed(socket->errorString());
                socket->deleteLater();
            });

    connect(socket, &QTcpSocket::disconnected, socket, [socket] {
        socket->deleteLater();
    });

    QTimer::singleShot(TCP_TIMEOUT_MS, this, [this, socket, finished] {
        if (*finished)
            return;
        *finished = true;
        emit tcpFailed(tr("Таймаут TCP-подключения"));
        socket->abort();
        socket->deleteLater();
    });

    socket->connectToHost(address, port);
}

// Запускает локальный эхо-сервер для проверки TCP.
bool NetworkService::startTcpEchoServer(const QHostAddress &address, quint16 port) {
    if (m_tcpServer.isListening())
        return true;

    if (!m_tcpServer.listen(address, port)) {
        emit tcpFailed(m_tcpServer.errorString());
        return false;
    }

    emit tcpServerStateChanged(
        tr("TCP-эхо-сервер запущен на %1:%2").arg(address.toString()).arg(port));
    return true;
}

// Останавливает эхо-сервер.
void NetworkService::stopTcpEchoServer() {
    if (!m_tcpServer.isListening())
        return;
    m_tcpServer.close();
    emit tcpServerStateChanged(tr("TCP-эхо-сервер остановлен"));
}

// Сообщает, запущен ли эхо-сервер.
bool NetworkService::isTcpEchoServerRunning() const {
    return m_tcpServer.isListening();
}
