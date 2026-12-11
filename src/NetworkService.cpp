#include "NetworkService.h"

#include <QNetworkReply>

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
        if (reply->error() != QNetworkReply::NoError) {
            emit httpFailed(reply->errorString());
        } else {
            emit httpFinished(reply->readAll());
        }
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
