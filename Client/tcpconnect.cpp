#include "tcpconnect.h"
#include <QTcpSocket>
#include <QString>
#include <QByteArray>
static const quint16 SERVER_PORT = 8888;
static const QString SERVER_IP = "127.0.0.1";
tcpConnect::tcpConnect(QObject *parent)
    : QObject{parent}
    ,_clntSocket(nullptr)
    ,_recvSize(0)
{
    initSocket();
}
void tcpConnect::onConnectServer()
{
    if(_clntSocket->state() == QAbstractSocket::UnconnectedState)
    {
        _clntSocket->connectToHost(SERVER_IP, SERVER_PORT);
    }
}

void tcpConnect::onSendJsonData(const QJsonObject& obj)
{
    QJsonDocument doc(obj);
    QByteArray data = doc.toJson(QJsonDocument::Compact);
    //使用大端存储
    quint32 len = data.size();
    QByteArray block;
    QDataStream out(&block, QIODevice::WriteOnly);
    out.setByteOrder(QDataStream::BigEndian);
    out << len;
    block.append(data);
    _clntSocket->write(block);
}

void tcpConnect::initSocket()
{
    if(_clntSocket != nullptr) return;
    _clntSocket = new QTcpSocket(this);
    connect(_clntSocket, &QTcpSocket::readyRead, this, [=](){
        // qDebug() << _clntSocket->readAll();
        _recvBuffer.append(_clntSocket->readAll());
        processServerDate();
    });
}

void tcpConnect::processServerDate()
{
    while(true)
    {
        if(_recvSize == 0)
        {
            if(_recvBuffer.size() < 4)
                break;
            QDataStream stream(_recvBuffer);
            stream.setByteOrder(QDataStream::BigEndian);
            stream>> _recvSize;
            _recvBuffer = _recvBuffer.mid(4);
        }
        quint32 needBytes = _recvSize;
        if(_recvBuffer.size() < needBytes)
        {
            break;//数据不足，等待更多数据
        }
        //获取完整的JSON数据
        QByteArray jsonData = _recvBuffer.left(needBytes);
        _recvBuffer = _recvBuffer.mid(needBytes);

        QJsonDocument doc = QJsonDocument::fromJson(jsonData);
        if(!doc.isNull())
        {
            QJsonObject obj = doc.object();
            emit serverOnMessage(obj);
            // qDebug() << "收到的数据是:" << obj;
            // qDebug() << "大小是：" << needBytes;
        }
        _recvSize = 0;
    }
}








