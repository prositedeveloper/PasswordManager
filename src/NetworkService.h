#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QUdpSocket>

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
