#include "tcpworker.h"
#include "qjsondocument.h"
#include <QByteArray>
#include <QPointer>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>
static const quint16 PORT = 8888;
tcpWorker::tcpWorker(QObject *parent)
    : QObject{parent}
    ,_tcpServer{nullptr}
{
    initServerSocket();
    qDebug() << "tcpWorker";
}

void tcpWorker::initServerSocket()
{
    _tcpServer = new QTcpServer(this);
}

void tcpWorker::processClientDate(QTcpSocket * const clnt_sock)
{
    // qDebug() << _tcpClients[clnt_sock];
    while(true)
    {
        if(!_recvBytes.contains(clnt_sock) || _recvBytes[clnt_sock] == 0)
        {
            if(_tcpClients[clnt_sock].size() < 4)
                break;
            QDataStream stream(_tcpClients[clnt_sock]);
            stream.setByteOrder(QDataStream::BigEndian);
            stream>>_recvBytes[clnt_sock];
            _tcpClients[clnt_sock] = _tcpClients[clnt_sock].mid(4);
        }
        quint32 needBytes = _recvBytes[clnt_sock];
        if(_tcpClients[clnt_sock].size() < needBytes)
        {
            break;//数据不足，等待更多数据
        }
        //获取完整的JSON数据
        QByteArray jsonData = _tcpClients[clnt_sock].left(needBytes);
        _tcpClients[clnt_sock] = _tcpClients[clnt_sock].mid(needBytes);

        QJsonDocument doc = QJsonDocument::fromJson(jsonData);
        if(!doc.isNull())
        {
            QJsonObject obj = doc.object();
            cmdHandler(clnt_sock, obj);
            // qDebug() << "收到的数据是:" << obj;
            // qDebug() << "大小是：" << needBytes;
        }
        _recvBytes[clnt_sock] = 0;
    }
}

void tcpWorker::onOpenButtonClicked()
{
    if(_tcpServer->isListening())
    {
        emit sendMessageBox(Flag::WARING, "The server has begun to listen to the port");
        return;
    }
    _tcpServer->listen(QHostAddress::Any, PORT);
    connect(_tcpServer, &QTcpServer::newConnection, this, &tcpWorker::newClientConnect);
    emit sendOpenSuccess();
}

void tcpWorker::onCloseButtonClicked()
{
    //停止接收新连接
    if(_tcpServer)
        _tcpServer->close();
    for(auto it = _tcpClients.begin(); it != _tcpClients.end(); ++it)
    {
        QTcpSocket* socket = it.key();
        if(socket && socket->state() == QAbstractSocket::ConnectedState)
        {
            socket->disconnectFromHost();//通知客户端断开连接
        }
        socket->close();
    }
    //清楚哈希表
    _tcpClients.clear();
    _recvBytes.clear();
    _userSessions.clear();
    _userSocketMap.clear();

    emit closeServerSuccess();
}

void tcpWorker::onSendTcpResponse(QTcpSocket *clnt_socket, CMD_FLAG cmd, CMD_FLAG status, const QString &message)
{
    sendResponse(clnt_socket, cmd, status, message);
}

void tcpWorker::onSendTcpLoginSuccess(QTcpSocket *clnt_socket, int userId)
{
    _userSessions[clnt_socket] = userId;
    _userSocketMap[userId] = clnt_socket;//双向映射保存在线状态
    sendResponse(clnt_socket, CMD_FLAG::ON_LOGIN, CMD_FLAG::SUCCESS, \
            QString("Login success, userId is: ")+QString::number(userId));
}

void tcpWorker::onSendTcpRegisterSuccess(QTcpSocket *clnt_socket, int userId)
{
    sendResponse(clnt_socket, CMD_FLAG::ON_REGIST, CMD_FLAG::SUCCESS,\
                 QString("Register success, userId is: ")+QString::number(userId));
}

void tcpWorker::newClientConnect()
{
    while(_tcpServer->hasPendingConnections())
    {
        //客户端断开连接如果delete会导致这个socket为nullptr，用pointer进行维护
        QTcpSocket* clientSocket = _tcpServer->nextPendingConnection();
        QPointer<QTcpSocket> guardedSocket = clientSocket;

        _tcpClients[clientSocket] = QByteArray();

        connect(guardedSocket, &QTcpSocket::readyRead, this, [=](){
            if(guardedSocket.isNull()) return;
            QTcpSocket* socket = guardedSocket.data();
            QByteArray data = socket->readAll();
            _tcpClients[socket].append(data);
            processClientDate(socket);
        });
    }
}

void tcpWorker::cmdHandler(QTcpSocket *clnt_socket, const QJsonObject &obj)
{
    QString cmdStr = obj["cmd"].toString();
    CMD_FLAG cmd = static_cast<CMD_FLAG>(cmdStr.toInt());
    switch(cmd)
    {
    case CMD_FLAG::LOGIN:
        handlerLogin(clnt_socket, obj);
        break;
    case CMD_FLAG::LOGOUT:
        handlerLogout(clnt_socket);
        break;
    case CMD_FLAG::REGIST:
        handlerRegister(clnt_socket, obj);
        break;
    case CMD_FLAG::UPDATA:
        handlerUpdata(clnt_socket, obj);
        break;
    default:
        break;
    }
}

/*
 * cmd: 1001 --login
 * username: xxxxxx
 * password: xxxxxx
 */
void tcpWorker::handlerLogin(QTcpSocket *clnt_socket, const QJsonObject &obj)
{
    QString username = obj["username"].toString();
    QString password = obj["password"].toString();
    if(username.isEmpty() || password.isEmpty())
    {
        sendResponse(clnt_socket, CMD_FLAG::ON_LOGIN, CMD_FLAG::MISSING_PARAM, "Username and password cannot be empty");
        return;
    }
    emit requestLogin(clnt_socket, username, password);//给sql线程发送查询信号
}
/*
 * cmd: 1003 -- register
 * username: xxx
 * password: xxx
 */
void tcpWorker::handlerRegister(QTcpSocket *clnt_socket, const QJsonObject &obj)
{
    QString username = obj["username"].toString();
    QString passwd = obj["password"].toString();
    if(username.isEmpty() || passwd.isEmpty())
    {
        sendResponse(clnt_socket, CMD_FLAG::ON_REGIST, CMD_FLAG::MISSING_PARAM, "Username and password cannot be empty");
        return;
    }
    //QSqlQuery query(_database);//需要创建一个单独的sql线程，通过不同的信号进行操作
    emit requestRegister(clnt_socket, username, passwd);
}

//退出登录
void tcpWorker::handlerLogout(QTcpSocket *clnt_socket)
{
    //在客户端判断，点击out按钮的时候必须是在线状态
    //在线状态不能修改账号密码
    //在客户端只处理映射删除就行
    if(!_userSessions.contains(clnt_socket))
    {
        sendResponse(clnt_socket, CMD_FLAG::ON_LOGOUT, CMD_FLAG::USER_NOT_EXISTS, "User not logged in");
        return;
    }
    int outUserId = _userSessions[clnt_socket];
    _userSessions.remove(clnt_socket);//删除clnt_socket的映射
    _userSocketMap.remove(outUserId);//删除userId对应的映射
    sendResponse(clnt_socket, CMD_FLAG::ON_LOGOUT, CMD_FLAG::SUCCESS, \
                 QString("user %1 logged out successfully").arg(outUserId));
}


void tcpWorker::handlerUpdata(QTcpSocket *clnt_socket, const QJsonObject &obj)
{
    qDebug() << obj;
    QJsonArray dataArray = obj["data"].toArray();
    if(dataArray.isEmpty())
    {
        sendResponse(clnt_socket, CMD_FLAG::ON_UPDATA, CMD_FLAG::MISSING_PARAM, "No data");
        return;
    }
    emit requestUpdate(dataArray, _userSessions[clnt_socket]);
}

//给client响应
void tcpWorker::sendResponse(QTcpSocket *clnt_socket, CMD_FLAG flag, CMD_FLAG status, const QString &message)
{
    QJsonObject resp;
    resp["cmd"]=QString::number(static_cast<int>(flag));
    resp["status"]=QString::number(static_cast<int>(status));
    resp["message"]=message;
    QByteArray jsonData = QJsonDocument(resp).toJson(QJsonDocument::Compact);
    quint32 len = jsonData.size();
    QByteArray stream;
    QDataStream out(&stream, QIODevice::WriteOnly);
    out.setByteOrder(QDataStream::BigEndian);
    out << len;
    stream.append(jsonData);
    clnt_socket->write(stream);
}


















