#include "NetworkService.h"

#include <QNetworkReply>
#include <QTimer>

namespace {
// Таймаут TCP-подключения, чтобы сетевая операция не блокировала UI бесконечно.
constexpr int TCP_TIMEOUT_MS = 3000;
} // namespace

NetworkService::NetworkService(QObject *parent)
    : QObject(parent) {
}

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

void NetworkService::sendUdp(const QHostAddress &address, quint16 port,
                             const QByteArray &payload) {
    const qint64 sent = m_udp.writeDatagram(payload, address, port);
    if (sent < 0)
        emit udpFailed(m_udp.errorString());
    else
        emit udpSent(tr("UDP-пакет отправлен (%1 байт)").arg(sent));
}

void NetworkService::sendTcp(const QHostAddress &address, quint16 port,
                             const QByteArray &payload) {
    if (m_tcp.state() != QAbstractSocket::UnconnectedState) {
        emit tcpFailed(tr("TCP-соединение уже активно"));
        return;
    }

    connect(&m_tcp, &QTcpSocket::connected, this, [this, payload] {
        m_tcp.write(payload);
        m_tcp.flush();
        emit tcpSent(tr("TCP-сообщение отправлено (%1 байт)").arg(payload.size()));
        m_tcp.disconnectFromHost();
    }, Qt::SingleShotConnection);

    connect(&m_tcp, &QTcpSocket::errorOccurred, this, [this] {
        emit tcpFailed(m_tcp.errorString());
    }, Qt::SingleShotConnection);

    QTimer::singleShot(TCP_TIMEOUT_MS, this, [this] {
        if (m_tcp.state() != QAbstractSocket::UnconnectedState &&
            m_tcp.state() != QAbstractSocket::ConnectedState) {
            emit tcpFailed(tr("Таймаут TCP-подключения"));
            m_tcp.abort();
        }
    });

    m_tcp.connectToHost(address, port);
}
