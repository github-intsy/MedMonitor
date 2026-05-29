#ifndef TCPWORKER_H
#define TCPWORKER_H

#include "cmdflag.h"
#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QString>
#include <QHash>
#include <QByteArray>
#include <QSqlDatabase>
class tcpWorker : public QObject
{
    Q_OBJECT
public:
    enum class Flag{
        ERROR,
        WARING
    };
public:
    explicit tcpWorker(QObject *parent = nullptr);
    void initServerSocket();
    quint16 getPort();
    void processClientDate(QTcpSocket* const clnt_sock);

signals:
    void sendMessageBox(Flag flag, const QString& message);
    void requestLogin(QTcpSocket* clnt_socket, const QString& username, const QString& password);
    void requestRegister(QTcpSocket* clnt_socket, const QString& username, const QString& password);
    void requestUpdate(const QJsonArray& dataArray, const int userId);
    void sendOpenSuccess();
    void closeServerSuccess();
public slots:
    void onOpenButtonClicked();
    void onCloseButtonClicked();
    void onSendTcpResponse(QTcpSocket* clnt_socket, CMD_FLAG cmd, CMD_FLAG status, const QString& message);
    void onSendTcpLoginSuccess(QTcpSocket* clnt_socket, int userId);
    void onSendTcpRegisterSuccess(QTcpSocket* clnt_socket, int userId);
private slots:
    void newClientConnect();

private:
    void cmdHandler(QTcpSocket* clnt_socket, const QJsonObject& obj);
    void handlerLogin(QTcpSocket* clnt_socket, const QJsonObject& obj);
    void handlerRegister(QTcpSocket* clnt_socket, const QJsonObject& obj);
    void handlerLogout(QTcpSocket* clnt_socket);
    void handlerUpdata(QTcpSocket* clnt_socket, const QJsonObject& obj);
    void sendResponse(QTcpSocket* clnt_socket, CMD_FLAG flag, CMD_FLAG status, const QString& message);

private:
    QTcpServer* _tcpServer;
    QHash<QTcpSocket*, QByteArray> _tcpClients;
    QHash<QTcpSocket*, quint32> _recvBytes;
    QHash<QTcpSocket* , int> _userSessions;//保存socket和userid的映射
    QHash<int, QTcpSocket*> _userSocketMap;//保存userid和socket的映射
};

#endif // TCPWORKER_H
