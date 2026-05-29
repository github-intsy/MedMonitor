#ifndef TCPCONNECT_H
#define TCPCONNECT_H

#include <QObject>
#include <QJsonObject>
#include <QByteArray>

class QTcpSocket;

class tcpConnect : public QObject
{
    Q_OBJECT

public:
    explicit tcpConnect(QObject *parent = nullptr);

signals:
    void serverOnMessage(QJsonObject obj);
public slots:
    void onConnectServer();
    void onSendJsonData(const QJsonObject& obj);
private:
    void initSocket();
    void processServerDate();
private:
    QTcpSocket* _clntSocket;
    QByteArray _recvBuffer;//接收数据缓冲区
    quint32 _recvSize;//存储接收的数据大小
};

#endif // TCPCONNECT_H
