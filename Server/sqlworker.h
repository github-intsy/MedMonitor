#ifndef SQLWORKER_H
#define SQLWORKER_H
#include "cmdflag.h"
#include <QObject>
#include <QSqlDatabase>
#include <QJsonArray>
#include <QString>
#include <QList>
class QTcpSocket;

class sqlWorker : public QObject
{
    Q_OBJECT
public:
    enum class FLAG
    {
        ERROR,
        WARNING,
        SUCCESS
    };

public:
    explicit sqlWorker(QObject *parent = nullptr);

signals:
    void sendMessageBox(FLAG flag, const QString& message);
    //让tcp发送消息
    void sendTcpResponse(QTcpSocket* clnt_socket, CMD_FLAG cmd, CMD_FLAG status, const QString& message);
    void sendTcpLoginSuccess(QTcpSocket* clnt_socket, int userId);
    void sendTcpRegisterSuccess(QTcpSocket* clnt_socket, int userId);
    void allUsersResult(const QList<UserInfor>& users);
    void healthDataResult(const QList<HealthData>& data, const QString& username);
public slots:
    void onRequestLogin(QTcpSocket* clnt_socket, const QString& username, const QString& password);
    void onRequestRegister(QTcpSocket* clnt_socket, const QString& username, const QString& password);
    void onRequestUpdata(const QJsonArray& dataArray, const int userId);
    void onRequestAllUsers();//查询所有用户
    void onRequestHealthData(const QString& username, qint64 startTime, qint64 endTime);//查询user_id时间a->b之间的数据
    void onAddUser(const QString& username, const QString& password);
    void onDelUser(const QString& username, const QString& password);
    void onSearchUser(const QString& username, const QString& password);
private:
    void initSqlDatabase();
private:
    QSqlDatabase _database;
};

#endif // SQLWORKER_H
